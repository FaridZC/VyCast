#pragma once

#include <QImage>
#include <atomic>
#include <mutex>
#include <thread>

// One writer (demux thread), one reader (GUI). Only keep the latest preview.
// All fields except stop are protected by mutex while the thread is running.
struct Receiver {
    std::mutex mutex;
    std::atomic_bool stop{false};
    QImage frame;
    QByteArray pcm;
    QString requestedFile, activeFile, message;
    bool finished = false;
    std::jthread worker;

    // Empty source selects the local TCP listener.
    explicit Receiver(QString source, QString recordAtStart = {});
    ~Receiver();
};
