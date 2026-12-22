// Exercise packet recording twice without reconnecting the laboratory receiver.
// Pass a local H.264 MKV with a keyframe at least once per second and >= 6 s.
#include "../src/receiver.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFileInfo>
#include <chrono>

using namespace std::chrono_literals;

int main(int argc,char** argv) {
    QCoreApplication app(argc,argv);
    if (argc!=2) return 1;
    QTemporaryDir out;
    if (!out.isValid()) return 2;
    Receiver r(app.arguments().at(1));
    auto waitFor = [&](const QString& name) {
        auto end = std::chrono::steady_clock::now()+2500ms;
        while (std::chrono::steady_clock::now()<end) {
            std::this_thread::sleep_for(10ms);
            std::lock_guard guard(r.mutex);
            if (r.finished || r.message.startsWith("Error")) return false;
            if (r.activeFile==name && !r.frame.isNull()) return true;
        }
        return false;
    };
    if (!waitFor({})) return 3;
    for (auto file : {"first.mkv","second.mkv"}) {
        auto path = out.filePath(file);
        {
            std::lock_guard guard(r.mutex);
            r.requestedFile=path;
        }
        if (!waitFor(path)) return 4;
        std::this_thread::sleep_for(350ms);
        {
            std::lock_guard guard(r.mutex);
            r.requestedFile.clear();
        }
        if (!waitFor({}) || QFileInfo(path).size()<1024) return 5;
    }
}
