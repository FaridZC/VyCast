#include "receiver.h"

#include <chrono>
#include <memory>
#include <stdexcept>
extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libswresample/swresample.h>
}

namespace {
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

void check(int result) {
    if (result < 0) {
        char detail[AV_ERROR_MAX_STRING_SIZE]{};
        av_strerror(result, detail, sizeof detail);
        throw std::runtime_error(detail);
    }
}

template<class T, void (*Release)(T**)>
struct Free {
    void operator()(T* ptr) const { Release(&ptr); }
};
using Packet = std::unique_ptr<AVPacket, Free<AVPacket, av_packet_free>>;
using Frame = std::unique_ptr<AVFrame, Free<AVFrame, av_frame_free>>;
using Decoder = std::unique_ptr<AVCodecContext, Free<AVCodecContext, avcodec_free_context>>;
using Input = std::unique_ptr<AVFormatContext, Free<AVFormatContext, avformat_close_input>>;

Decoder decoder(AVStream* stream) {
    auto codec = avcodec_find_decoder(stream->codecpar->codec_id);
    if (!codec) throw std::runtime_error("Códec no disponible");
    Decoder ctx(avcodec_alloc_context3(codec));
    if (!ctx) throw std::bad_alloc();
    check(avcodec_parameters_to_context(ctx.get(), stream->codecpar));
    ctx->pkt_timebase = stream->time_base;
    check(avcodec_open2(ctx.get(), codec, nullptr));
    return ctx;
}

struct Recorder {
    AVFormatContext* out = nullptr;
    int64_t origin = 0;
    bool started = false;

    void open(QString path, AVStream* video, AVStream* audio, int64_t start) {
        origin = start;
        check(avformat_alloc_output_context2(&out, nullptr, "matroska", path.toUtf8().constData()));
        for (auto stream : {video, audio}) {
            if (!stream) continue;
            auto dst = avformat_new_stream(out, nullptr);
            if (!dst) throw std::bad_alloc();
            check(avcodec_parameters_copy(dst->codecpar, stream->codecpar));
            dst->codecpar->codec_tag = 0;
            dst->time_base = stream->time_base;
            dst->avg_frame_rate = stream->avg_frame_rate;
        }
        check(avio_open(&out->pb, out->url, AVIO_FLAG_WRITE));
        check(avformat_write_header(out, nullptr));
        started = true;
    }

    void write(const AVPacket* packet, AVStream* stream, int index) {
        Packet copy(av_packet_clone(packet));
        if (!copy) throw std::bad_alloc();
        auto shift = av_rescale_q(origin, AV_TIME_BASE_Q, stream->time_base);
        if (copy->pts != AV_NOPTS_VALUE) copy->pts -= shift;
        if (copy->dts != AV_NOPTS_VALUE) copy->dts -= shift;
        copy->stream_index = index;
        copy->pos = -1;
        av_packet_rescale_ts(copy.get(), stream->time_base, out->streams[index]->time_base);
        check(av_interleaved_write_frame(out, copy.get()));
    }

    int close() {
        if (!out) return 0;
        int result = started ? av_write_trailer(out) : 0;
        int io = avio_closep(&out->pb);
        avformat_free_context(out);
        out = nullptr;
        started = false;
        return result < 0 ? result : io;
    }

    ~Recorder() { close(); }
};

struct Preview {
    SwsContext* scale = nullptr;
    SwrContext* resample = nullptr;

    ~Preview() {
        sws_freeContext(scale);
        swr_free(&resample);
    }

    void video(Receiver& r, AVFrame* f) {
        scale = sws_getCachedContext(scale, f->width, f->height, AVPixelFormat(f->format),
            f->width, f->height, AV_PIX_FMT_BGRA, SWS_BILINEAR, nullptr, nullptr, nullptr);
        if (!scale) throw std::runtime_error("Formato de vídeo incompatible");
        QImage image(f->width, f->height, QImage::Format_RGB32);
        if (image.isNull()) throw std::bad_alloc();
        uint8_t* planes[] = {image.bits(), nullptr, nullptr, nullptr};
        int strides[] = {int(image.bytesPerLine()), 0, 0, 0};
        check(sws_scale(scale, f->data, f->linesize, 0, f->height, planes, strides));
        std::lock_guard guard(r.mutex);
        r.frame = std::move(image);
    }

    void audio(Receiver& r, AVFrame* f) {
        if (!resample) {
            AVChannelLayout stereo = AV_CHANNEL_LAYOUT_STEREO;
            check(swr_alloc_set_opts2(&resample, &stereo, AV_SAMPLE_FMT_S16, 48000,
                &f->ch_layout, AVSampleFormat(f->format), f->sample_rate, 0, nullptr));
            check(swr_init(resample));
        }
        int count = swr_get_out_samples(resample, f->nb_samples);
        check(count);
        QByteArray block(count * 4, Qt::Uninitialized);
        auto data = reinterpret_cast<uint8_t*>(block.data());
        int n = swr_convert(resample, &data, count, (const uint8_t**)f->extended_data, f->nb_samples);
        check(n);
        std::lock_guard guard(r.mutex);
        r.pcm.append(block.constData(), n * 4);
        if (r.pcm.size() > 48000) r.pcm.remove(0, r.pcm.size() - 48000);
    }
};

void run(Receiver& r, const QString& source) {
    const bool live = source.isEmpty();
    auto raw = avformat_alloc_context();
    if (!raw) throw std::bad_alloc();
    raw->interrupt_callback = {[](void* p) -> int { return static_cast<Receiver*>(p)->stop.load(); }, &r};
    raw->max_analyze_duration = 300000;
    raw->probesize = 512 * 1024;
    QByteArray url = live ? QByteArray("tcp://127.0.0.1:47832?listen=1") : source.toUtf8();
    check(avformat_open_input(&raw, url.constData(), av_find_input_format("matroska"), nullptr));
    Input in(raw);
    check(avformat_find_stream_info(raw, nullptr));
    int vi = av_find_best_stream(raw, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
    check(vi);
    int ai = av_find_best_stream(raw, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
    AVStream* video = raw->streams[vi];
    AVStream* audio = ai >= 0 ? raw->streams[ai] : nullptr;
    auto vd = decoder(video);
    auto ad = audio ? decoder(audio) : Decoder{};
    Frame frame(av_frame_alloc());
    Packet packet(av_packet_alloc());
    if (!frame || !packet) throw std::bad_alloc();
    Preview preview;
    Recorder rec;
    QString current;
    auto start = Clock::now();
    int64_t first = AV_NOPTS_VALUE;

    auto decode = [&](bool isVideo, AVPacket* p) {
        auto ctx = isVideo ? vd.get() : ad.get();
        check(avcodec_send_packet(ctx, p));
        while (!r.stop) {
            int result = avcodec_receive_frame(ctx, frame.get());
            if (result == AVERROR(EAGAIN) || result == AVERROR_EOF) break;
            check(result);
            if (isVideo) preview.video(r, frame.get());
            else preview.audio(r, frame.get());
        }
    };

    while (!r.stop) {
        av_packet_unref(packet.get());
        int result = av_read_frame(raw, packet.get());
        if (result == AVERROR_EOF || r.stop) break;
        check(result);
        bool isVideo = packet->stream_index == vi;
        if (!isVideo && packet->stream_index != ai) continue;
        auto stream = isVideo ? video : audio;
        auto ts = packet->dts != AV_NOPTS_VALUE ? packet->dts : packet->pts;
        if (ts == AV_NOPTS_VALUE) continue;
        int64_t time = av_rescale_q(ts, stream->time_base, AV_TIME_BASE_Q);
        if (first == AV_NOPTS_VALUE) first = time;
        if (!live) {
            auto due = start + std::chrono::microseconds(time - first);
            while (!r.stop && Clock::now() < due) std::this_thread::sleep_for(2ms);
            if (r.stop) break;
        }

        QString requested;
        {
            std::lock_guard guard(r.mutex);
            requested = r.requestedFile;
        }
        try {
            if (current != requested && rec.started) {
                current.clear();
                check(rec.close());
                std::lock_guard guard(r.mutex);
                r.activeFile.clear();
                r.message = "Grabación guardada";
            }
            if (!requested.isEmpty() && !rec.started && isVideo && (packet->flags & AV_PKT_FLAG_KEY)) {
                rec.open(requested, video, audio, time);
                current = requested;
                std::lock_guard guard(r.mutex);
                r.activeFile = current;
                r.message.clear();
            }
            if (rec.started) rec.write(packet.get(), stream, isVideo ? 0 : 1);
        } catch (const std::exception& e) {
            rec.close();
            current.clear();
            std::lock_guard guard(r.mutex);
            r.activeFile.clear();
            r.requestedFile.clear();
            r.message = QString("Error de grabación: ") + e.what();
        }
        decode(isVideo, packet.get());
    }
    check(rec.close());
    if (!r.stop) {
        decode(true, nullptr);
        if (audio) decode(false, nullptr);
    }
}
} // namespace

Receiver::Receiver(QString source, QString recordAtStart) : requestedFile(recordAtStart) {
    worker = std::jthread([this, source] {
        QString error;
        try {
            run(*this, source);
        } catch (const std::exception& e) {
            error = QString::fromUtf8(e.what());
        }
        std::lock_guard guard(mutex);
        if (!error.isEmpty() && !stop) message = "Error: " + error;
        finished = true;
    });
}

Receiver::~Receiver() {
    stop = true;
    if (worker.joinable()) worker.join();
}
