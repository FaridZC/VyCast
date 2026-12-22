#include "mobile.h"
#include <QCoreApplication>
#include <QDir>
#include <QSettings>
#include <QRegularExpression>
#include <QStandardPaths>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

QString libraryPath() {
    QString base = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    if (base.isEmpty()) base = QDir::homePath();
    return QSettings().value("directory", base + "/VyCast").toString();
}

QString appTool(const QString& relative) {
    return QCoreApplication::applicationDirPath() + "/" + relative;
}

QString usbError(const QString& text) {
    if (text.contains("unauthorized", Qt::CaseInsensitive))
        return "Desbloquea Android y acepta «Permitir depuración USB» en el teléfono. Vuelve a buscar.";
    if (text.contains("offline", Qt::CaseInsensitive))
        return "El dispositivo no responde. Vuelve a conectar el cable y desbloquea el teléfono.";
    if (text.contains("more than", Qt::CaseInsensitive))
        return "Conecta un solo teléfono Android por USB y vuelve a buscar.";
    if (text.contains("cannot connect", Qt::CaseInsensitive))
        return "ADB no responde. Cierra otras herramientas de depuración y vuelve a buscar.";
    return "No se detectó Android. Comprueba el cable de datos, la depuración USB y el controlador de Windows.";
}

extern "C" unsigned vy_edge(unsigned, unsigned, unsigned);

// scrcpy limits the long edge. A 20:9 phone needs 2400 to retain 1080 on the short edge.
int maxEdge(int height, const QString& wmSize) {
    auto matches = QRegularExpression(R"((\d{2,5})x(\d{2,5}))").globalMatch(wmSize);
    int edge = int(vy_edge(height,0,0));
    while (matches.hasNext()) {
        auto match = matches.next();
        int w = match.captured(1).toInt(), h = match.captured(2).toInt();
        if (qMin(w,h) < 100) continue;
        edge = int(vy_edge(height,w,h));
    }
    return edge;
}

QStringList androidArgs(Profile p, int edge, const QString& serial, const QString& recording) {
    QStringList args{"--serial=" + serial, "--window-title=VyCast · Android",
        "--video-codec=h264", "--max-size=" + QString::number(edge),
        "--max-fps=" + QString::number(p.fps), "--video-bit-rate=" + QString::number(p.bitrate) + "M"};
    args << "--print-fps";
    if (p.control && p.uhid) args << "--mouse=uhid" << "--keyboard=uhid";
    if (p.control && !p.clipboard) args << "--no-clipboard-autosync";
    if (p.control && p.screenOff) args << "--turn-screen-off";
    if (!p.audio) args << "--no-audio";
    if (!p.control) args << "--no-control";
    if (!recording.isEmpty()) args << "--record=" + recording + ".mkv";
    return args;
}

QStringList airplayArgs(Profile p, const QString& pin, const QString& recording, bool compatibility) {
    QStringList args{"-n", "VyCast", "-nh", "-s", QString("%1x%2").arg(p.height * 16 / 9).arg(p.height),
                     "-fps", QString::number(p.fps), "-pin", pin,
                     "-vs", "d3d11videosink", "-as", p.audio && !compatibility ? "wasapisink" : "0"};
    if (compatibility) args << "-avdec";
    if (!recording.isEmpty()) args << "-mp4" << recording;
    return args;
}

void configureAirplay(QProcess& process) {
    auto env = QProcessEnvironment::systemEnvironment();
    // A system GStreamer installation may override the packaged registry or plugins.
    for (const auto& key : env.keys())
        if (key.startsWith("GST_", Qt::CaseInsensitive)) env.remove(key);
    env.remove("UXPLAYRC");
    auto runtime = appTool("airplay/");
    env.insert("PATH", QDir::toNativeSeparators(runtime + "bin") + QDir::listSeparator() + env.value("PATH"));
    env.insert("GST_PLUGIN_SYSTEM_PATH_1_0", QDir::toNativeSeparators(runtime + "lib/gstreamer-1.0"));

    env.insert("GST_REGISTRY_FORK", "no");
    auto data = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(data);
    // Refresh the versioned registry after upgrades or moving the portable folder.
    env.insert("GST_REGISTRY_UPDATE", "yes");
    env.insert("GST_REGISTRY", QDir::toNativeSeparators(data + "/gst-" +
               QCoreApplication::applicationVersion() + ".bin"));
    env.insert("HOME", QDir::toNativeSeparators(data));
    process.setProcessEnvironment(env);
#ifdef Q_OS_WIN
    // Dedicated hidden console allows sending Ctrl+C to UxPlay only.
    process.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* a) {
        a->flags &= ~CREATE_NO_WINDOW;
        a->flags |= CREATE_NEW_CONSOLE;
        a->startupInfo->dwFlags |= STARTF_USESHOWWINDOW;
        a->startupInfo->wShowWindow = SW_HIDE;
    });
#endif
}

void closeMobile(QProcess& process, bool apple) {
    if (process.state() == QProcess::NotRunning) return;
#ifdef Q_OS_WIN
    if (apple && process.processId() && AttachConsole(DWORD(process.processId()))) {
        SetConsoleCtrlHandler(nullptr, TRUE);
        GenerateConsoleCtrlEvent(CTRL_C_EVENT, 0);
        process.waitForFinished(2500);
        FreeConsole();
        SetConsoleCtrlHandler(nullptr, FALSE);
    }
#else
    Q_UNUSED(apple);
#endif
    if (process.state() != QProcess::NotRunning) {
        process.terminate();
        if (!process.waitForFinished(2500)) {
            process.kill();
            process.waitForFinished(1000);
        }
    }
}
