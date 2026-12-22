#include "receiver.h"
#include "home.h"
#include <QFile>
#include <QApplication>
#include <QAudioSink>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QShortcut>
#include <QStandardPaths>
#include <QTimer>
#include <QUuid>
#include <QUrl>
#include <QDateTime>
#include <QElapsedTimer>
#include <memory>

class Screen : public QWidget {
public:
    QImage picture;
    QString hint = "Inicia la demo o abre un vídeo MKV";
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.fillRect(rect(), QColor("#090c12"));
        if (picture.isNull()) {
            p.setPen(QColor("#c2cce0"));
            p.drawText(rect(), Qt::AlignCenter, hint);
            return;
        }
        QSize fit = picture.size().scaled(size(), Qt::KeepAspectRatio);
        QRect box(QPoint{}, fit);
        box.moveCenter(rect().center());
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.drawImage(box, picture);
    }
};

class Window : public QWidget {
    Screen screen;
    QLabel status, stats;
    QPushButton demo{"Demo"}, open{"Abrir MKV"}, listen{"Escuchar"}, stop{"Detener"};
    QPushButton record{"Grabar"}, shot{"Captura"}, mute{"Silenciar"}, folder{"Carpeta"};
    std::unique_ptr<Receiver> receiver;
    std::unique_ptr<QAudioSink> sink;
    QIODevice* output = nullptr;
    QTimer timer;
    QElapsedTimer elapsed;
    int frames = 0;
    const QString target = libraryPath();

    QString path(QString extension) {
        QDir().mkpath(target);
        return target + "/VyCast-" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-")
             + QUuid::createUuid().toString(QUuid::Id128).left(8) + extension;
    }

    void controls(bool running) {
        demo.setEnabled(!running);
        open.setEnabled(!running);
        listen.setEnabled(!running);
        stop.setEnabled(running);
        record.setEnabled(running);
        shot.setEnabled(!screen.picture.isNull());
        record.setText("Grabar");
        record.setChecked(false);
    }

    void begin(const QString& source) {
        screen.picture = {};
        screen.hint = source.isEmpty() ? "Esperando señal en 127.0.0.1:47832" : "Abriendo vídeo…";
        screen.update();
        status.setText(screen.hint);
        stats.clear();
        frames = 0;
        elapsed.start();
        receiver = std::make_unique<Receiver>(source);
        controls(true);
    }

    void tick() {
        if (!receiver) return;
        QByteArray audio;
        bool done;
        {
            std::lock_guard guard(receiver->mutex);
            if (receiver->frame.cacheKey() != screen.picture.cacheKey()) {
                screen.picture = receiver->frame;
                screen.update();
                shot.setEnabled(true);
                ++frames;
            }
            audio.swap(receiver->pcm);
            done = receiver->finished;
            bool pending = !receiver->requestedFile.isEmpty();
            record.setChecked(pending);
            record.setText(pending ? "Parar grabación" : "Grabar");
            if (!receiver->message.isEmpty()) status.setText(receiver->message);
            else if (!receiver->activeFile.isEmpty()) status.setText("●  Grabando en MKV");
            else if (pending) status.setText("Esperando fotograma clave…");
            else if (!screen.picture.isNull() && status.text() == screen.hint)
                status.setText("Reproduciendo");
            if (done) {
                if (receiver->message.isEmpty())
                    status.setText(receiver->activeFile.isEmpty() ? "Sesión finalizada" : "Grabación guardada");
                if (screen.picture.isNull()) {
                    screen.hint = "Sin señal";
                    screen.update();
                }
            }
        }
        if (!audio.isEmpty()) {
            if (!sink) {
                QAudioFormat format;
                format.setSampleRate(48000);
                format.setChannelCount(2);
                format.setSampleFormat(QAudioFormat::Int16);
                sink = std::make_unique<QAudioSink>(format);
                sink->setVolume(mute.isChecked() ? 0.f : 1.f);
                output = sink->start();
            }
            if (output) output->write(audio);
        }
        if (elapsed.elapsed() >= 1000 && !screen.picture.isNull()) {
            stats.setText(QString("%1 × %2    %3 FPS de vista previa")
                .arg(screen.picture.width()).arg(screen.picture.height())
                .arg(qRound(frames * 1000.0 / elapsed.elapsed())));
            elapsed.restart();
            frames = 0;
        }
        if (done) {
            receiver.reset();
            sink.reset();
            output = nullptr;
            controls(false);
            stats.clear();
        }
    }

public:
    explicit Window(const QString& source) {
        setWindowTitle("VyCast · Reproductor");
        resize(1000, 670);
        setStyleSheet(R"(
            QWidget { background:#121824; color:#e7ecf6; font:14px "Segoe UI"; }
            QLabel#logo { color:#78ead2; font:bold 23px "Segoe UI"; }
            QPushButton { background:#242e40; border-radius:7px; padding:10px 15px; }
            QPushButton:hover { background:#37435c; }
            QPushButton#rec { background:#76e4c8; color:#101825; font-weight:bold; }
            QPushButton#rec:checked { background:#ff737a; }
            QPushButton:disabled, QPushButton#rec:disabled { background:#1d2431; color:#768297; }
        )");
        auto layout = new QVBoxLayout(this);
        layout->setContentsMargins(18, 15, 18, 15);
        layout->setSpacing(14);
        auto top = new QHBoxLayout;
        auto logo = new QLabel("VyCast");
        logo->setObjectName("logo");
        top->addWidget(logo);
        top->addStretch();
        for (auto b : {&demo, &open, &listen, &stop}) top->addWidget(b);
        layout->addLayout(top);
        layout->addWidget(&screen, 1);
        auto info = new QHBoxLayout;
        info->addWidget(&status, 1);
        info->addWidget(&stats);
        layout->addLayout(info);
        auto bottom = new QHBoxLayout;
        record.setCheckable(true);
        record.setObjectName("rec");
        record.setShortcut(QKeySequence("Ctrl+R"));
        shot.setShortcut(QKeySequence("Ctrl+S"));
        mute.setCheckable(true);
        for (auto b : {&record, &shot, &mute}) bottom->addWidget(b);
        bottom->addStretch();
        bottom->addWidget(&folder);
        layout->addLayout(bottom);
        controls(false);
        status.setText("Listo   /   F11 para pantalla completa");
        connect(&demo, &QPushButton::clicked, this, [this] {
            begin(QCoreApplication::applicationDirPath() + "/demo.mkv");
        });
        connect(&open, &QPushButton::clicked, this, [this] {
            auto file = QFileDialog::getOpenFileName(this, "Abrir vídeo", {}, "Matroska (*.mkv)");
            if (!file.isEmpty()) begin(file);
        });
        connect(&listen, &QPushButton::clicked, this, [this] { begin({}); });
        connect(&stop, &QPushButton::clicked, this, [this] {
            receiver->stop = true;
            controls(false);
            demo.setEnabled(false);
            open.setEnabled(false);
            listen.setEnabled(false);
        });
        connect(&record, &QPushButton::clicked, this, [this](bool enabled) {
            auto file = enabled ? path(".mkv") : QString{};
            std::lock_guard guard(receiver->mutex);
            receiver->message.clear();
            receiver->requestedFile = file;
            status.setText(enabled ? "Esperando fotograma clave…" : "Reproduciendo");
        });
        connect(&shot, &QPushButton::clicked, this, [this] {
            bool ok = screen.picture.save(path(".png"));
            status.setText(ok ? "Captura guardada" : "Error al guardar PNG");
        });
        connect(&mute, &QPushButton::clicked, this, [this](bool muted) {
            if (sink) sink->setVolume(muted ? 0.f : 1.f);
            mute.setText(muted ? "Activar sonido" : "Silenciar");
        });
        connect(&folder, &QPushButton::clicked, this, [this] {
            if (!QDir().mkpath(target) || !QDesktopServices::openUrl(QUrl::fromLocalFile(target)))
                status.setText("No se pudo abrir " + target);
        });
        new QShortcut(QKeySequence("F11"), this, [this] {
            if (isFullScreen()) showNormal(); else showFullScreen();
        });
        connect(&timer, &QTimer::timeout, this, &Window::tick);
        timer.setTimerType(Qt::PreciseTimer);
        timer.start(8);
        if (!source.isNull()) begin(source);
    }
};

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    auto args = app.arguments();
    if (args.size() == 5 && args[1] == "--smoke") {
        if (QFile::exists(args[3]) || QFile::exists(args[4])) return 2;
        Receiver receiver(args[2] == "--listen" ? QString{} : args[2], args[3]);
        receiver.worker.join();
        if (!receiver.message.isEmpty() || receiver.activeFile.isEmpty()) return 3;
        return receiver.frame.save(args[4]) ? 0 : 4;
    }
    app.setOrganizationName("VyCast");
    app.setApplicationName("VyCast");
    app.setApplicationVersion("0.3.2");
#ifdef Q_OS_WIN
    if (args.contains("--test-surface")) {
        QWidget fixture;
        fixture.resize(250,400);
        fixture.show();
        QTimer::singleShot(20000,&app,&QApplication::quit);
        return app.exec();
    }
#endif
    Home window([](const QString& source) {
        auto player = new Window(source);
        player->setAttribute(Qt::WA_DeleteOnClose);
        player->show();
    });
    window.show();
    if (args.contains("--check-airplay")) window.checkAirplay(args.contains("--compatible"));
#ifdef Q_OS_WIN
    if (args.contains("--check-stage")) window.checkStage();
#endif
    return app.exec();
}
