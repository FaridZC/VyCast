#include "home.h"
#include <QRegularExpression>
#include <QTimer>
#include <QComboBox>
#include <QCheckBox>
extern "C" int vy_charge(int,int);
extern "C" int vy_temp_valid(int);
extern "C" int vy_observed_fps(const unsigned char*,size_t);
#include <QStackedWidget>
#include <QLabel>
#include <QPushButton>
#include <QCursor>
#include <QDateTime>
#include <QDir>
#include <QScreen>
#include <QShortcut>
#include <QSettings>
#include <QVBoxLayout>
#include <QMessageBox>
#ifdef Q_OS_WIN
#include <qt_windows.h>
namespace {
struct Search { DWORD pid; HWND found; };
BOOL CALLBACK findMirror(HWND window, LPARAM data) {
    auto& target = *reinterpret_cast<Search*>(data);
    DWORD pid = 0;
    GetWindowThreadProcessId(window,&pid);
    RECT bounds{};
    if (pid == target.pid && IsWindowVisible(window) && !GetWindow(window,GW_OWNER)
            && GetClientRect(window,&bounds) && bounds.right > 64 && bounds.bottom > 64) {
        target.found = window;
        return FALSE;
    }
    return TRUE;
}
}
#endif

// Host only the visible top-level video window owned by our receiver process.
// The renderer keeps handling its own input, scaling and aspect ratio.
void Home::dock() {
#ifdef Q_OS_WIN
    if (mirror.state()!=QProcess::Running || !mirror.processId() || external) return;
    auto parent = reinterpret_cast<HWND>(surface->winId());
    auto win = reinterpret_cast<HWND>(child);
    DWORD pid = 0;
    if (win) GetWindowThreadProcessId(win,&pid);
    if (!win || pid != DWORD(mirror.processId())) {
        child = 0;
        Search search{DWORD(mirror.processId()),nullptr};
        EnumWindows(findMirror,reinterpret_cast<LPARAM>(&search));
        win = search.found;
        if (!win) return;
        LONG_PTR old = GetWindowLongPtrW(win,GWL_STYLE);
        SetWindowLongPtrW(win,GWL_STYLE,(old & ~(WS_POPUP|WS_OVERLAPPEDWINDOW)) | WS_CHILD);
        SetLastError(ERROR_SUCCESS);
        if (!SetParent(win,parent) && GetLastError()!=ERROR_SUCCESS) {
            SetWindowLongPtrW(win,GWL_STYLE,old);
            external = true;
            sessionText->setText("Windows mantuvo el vídeo en una ventana separada.");
            return;
        }
        child = reinterpret_cast<quintptr>(win);
        SetWindowPos(win,nullptr,0,0,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED|SWP_NOACTIVATE);
        sessionText->setText(active == Apple ? "AirPlay" : "Android");
    }
    RECT box{}, actual{};
    GetClientRect(parent,&box);
    GetWindowRect(win,&actual);
    MapWindowPoints(nullptr,parent,reinterpret_cast<POINT*>(&actual),2);
    if (!EqualRect(&box,&actual) && box.right && box.bottom)
        SetWindowPos(win,nullptr,0,0,box.right,box.bottom,SWP_NOACTIVATE|SWP_NOZORDER|SWP_ASYNCWINDOWPOS);
#endif
}

void Home::buildStage() {
    auto stage = new QWidget;
    stage->setObjectName("page");
    auto body = new QVBoxLayout(stage);
    auto top = new QHBoxLayout;
    sessionText = new QLabel("Sin conexión");
    sessionText->setObjectName("name");
    top->addWidget(sessionText,1);
    auto action = [this](QHBoxLayout* layout,QString title,auto fn) {
        auto b = new QPushButton(title);
        b->setCursor(Qt::PointingHandCursor);
        layout->addWidget(b);
        connect(b,&QPushButton::clicked,this,fn);
        return b;
    };
    gaming = action(top,"Gamer",[this]{ showMetrics(); });
    gaming->setCheckable(true);
    gaming->setToolTip("Mostrar estadísticas a la izquierda · Ctrl+G");
    gaming->setStyleSheet("QPushButton:checked {background:#087861; color:white; border-color:#28ae90;}");
    new QShortcut(QKeySequence("Ctrl+G"),this,[this]{
        if (pages->currentIndex()==Stage && !mini) gaming->click();
    });
    action(top,"Tema",[this]{ cycleTheme(); });
    action(top,"Flotante",[this]{ setMini(!mini); });
    auto fullscreen = [this] {
        if (mini) setMini(false);
        if (isFullScreen()) { showNormal(); rail->show(); }
        else { rail->hide(); showFullScreen(); }
    };
    action(top,"F11",fullscreen);
    action(top,"Salir",[this]{ if (active<0 || stop()) go(Connect); });
    body->addLayout(top);
    surface = new QWidget;
    surface->setObjectName("surface");
    surface->setAttribute(Qt::WA_NativeWindow);
    surface->setAttribute(Qt::WA_StyledBackground);
    surface->setStyleSheet("#surface { background:#05080c; border:0; }");
    warning = new QLabel;
    warning->setWordWrap(true);
    warning->setTextFormat(Qt::PlainText);
    warning->setObjectName("quiet");
    warning->hide();
    body->addWidget(warning);
    auto viewport = new QHBoxLayout;
    viewport->setSpacing(10);
    monitor = new QWidget;
    monitor->setAttribute(Qt::WA_StyledBackground);
    monitor->setObjectName("panel");
    monitor->setFixedWidth(164);
    auto grid = new QVBoxLayout(monitor);
    grid->setContentsMargins(14,16,14,16);
    grid->setSpacing(3);
    auto title = new QLabel("MODO GAMER");
    title->setObjectName("tag");
    grid->addWidget(title);
    auto field = [grid](QString caption) {
        grid->addSpacing(8);
        auto key = new QLabel(caption);
        key->setObjectName("small");
        grid->addWidget(key);
        auto value = new QLabel("—");
        value->setTextFormat(Qt::PlainText);
        value->setStyleSheet("font:600 15px 'Segoe UI';");
        grid->addWidget(value);
        return value;
    };
    liveFps = field("FPS de pantalla");
    liveFps->setObjectName("liveFps");
    liveFps->setStyleSheet("font:bold 29px 'Segoe UI'; color:#18b895;");
    liveSize = field("Resolución");
    liveBattery = field("Batería");
    liveTemp = field("Temp. de batería");
    liveLink = field("Conexión");
    grid->addStretch();
    liveProfile = field("Objetivo");
    liveProfile->setStyleSheet("font:600 12px 'Segoe UI';");
    monitor->hide();
    viewport->addWidget(monitor);
    viewport->addWidget(surface,1);
    body->addLayout(viewport,1);
    auto info = new QLabel("Selecciona un dispositivo en Conexión.");
    info->setStyleSheet("color:#bbc8db;");
    info->setAlignment(Qt::AlignCenter);
    auto surfaceLayout = new QVBoxLayout(surface);
    surfaceLayout->addWidget(info);
    hint = info;
    stats = new QLabel;
    stats->setAlignment(Qt::AlignCenter);
    body->addWidget(stats);
    controls = new QWidget;
    auto bar = new QHBoxLayout(controls);
    bar->setContentsMargins(0,2,0,2);
    bar->addStretch();
    action(bar,"Captura",[this] {
        if (!child || !surface->isVisible()) return;
        auto photo = surface->screen()->grabWindow(surface->winId());
        auto path = libraryPath()+"/Pantalla-"+QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz")+".png";
        stats->setText(!photo.isNull() && QDir().mkpath(libraryPath()) && photo.save(path)
            ? "Captura guardada en Galería" : "No se pudo guardar la captura.");
    });
    action(bar,"Galería",[this] { if (mini) setMini(false); go(Gallery); });
    action(bar,"Desconectar",[this] { if (stop()) go(Connect); });
    bar->addStretch();
    body->addWidget(controls);
    pages->addWidget(stage);
    new QShortcut(QKeySequence("F11"),this,[this,fullscreen]{ if (pages->currentIndex()==Stage) fullscreen(); });
    new QShortcut(QKeySequence("Escape"),this,[this] {
        if (mini) setMini(false);
        if (isFullScreen()) {showNormal(); rail->show();}
    });
    watch = new QTimer(this);
    watch->setInterval(200);
    connect(watch,&QTimer::timeout,this,[this] {
        dock();
        if (!fps.isEmpty() && ++age > 25) { fps.clear(); updateStats(); }
        const auto mouse = QCursor::pos();
        if (mouse != previousMouse || controls->underMouse()) idle = 0;
        previousMouse = mouse;
        controls->setVisible(!mini && (!child || idle++ < 15));
        if (active==Android && ticks++ % 150 == 0 && adb.state()==QProcess::NotRunning) {
            auto id = serial;
            adbCommand({"-s",id,"shell","dumpsys","battery"},[this,id](bool ok,QString s) {
                if (active==Android && serial==id) readBattery(ok ? s : QString());
            });
        }
    });
}

void Home::updateStats() {
    QStringList parts;
    if (!recordName.isEmpty()) parts << "● Grabación solicitada";
    if (!gaming->isChecked()) {
        if (!battery.isEmpty()) parts << battery;
        if (!dimensions.isEmpty()) parts << dimensions;
        if (!fps.isEmpty()) parts << fps + " FPS";
    }
    auto known = [](const QString& value) {return value.isEmpty() ? QString("—") : value;};
    liveBattery->setText(known(battery));
    liveTemp->setText(known(temperature));
    liveFps->setText(known(fps));
    liveSize->setText(known(dimensions));
    liveLink->setText(active==Apple ? "AirPlay" : serial.contains(':') ? "Wi-Fi" : "USB");
    liveProfile->setText(QString("%1p · %2 FPS").arg(running.height).arg(running.fps) +
                         (active==Android ? QString("\n%1 Mbps").arg(running.bitrate) : QString()));
    stats->setText(parts.join("    ·    "));
}

void Home::setMini(bool on) {
    if (on == mini) return;
    if (isFullScreen()) showNormal();
    if (on) previousGeometry = saveGeometry();
    mini = on;
    showMetrics();
    rail->setVisible(!mini);
    stats->setVisible(!mini);
    controls->setVisible(!mini);
    setMinimumSize(mini ? QSize(420,280) : QSize(800,540));
    setWindowFlag(Qt::WindowStaysOnTopHint,mini);
    if (mini) resize(470,500);
    else restoreGeometry(previousGeometry);
    show();
}

void Home::closeRenderer() {
#ifdef Q_OS_WIN
    if (child && active == Android) {
        auto win = reinterpret_cast<HWND>(child);
        DWORD owner = 0;
        GetWindowThreadProcessId(win,&owner);
        if (owner && owner == DWORD(mirror.processId())) {
            PostMessageW(win,WM_CLOSE,0,0);
            if (mirror.waitForFinished(3000)) return;
        }
    }
#endif
    closeMobile(mirror,active == Apple);
}

#ifdef Q_OS_WIN
// Exercise the same cross-process embedding with a harmless test window.
void Home::checkStage() {
    active = Android;
    go(Stage);
    gaming->click();
    readLog("INFO: Texture (D3D11VA): 1080x2400\nINFO: 5");
    readLog("9 fps (+1 frames skipped)\n");
    readBattery("level: 68\nscale: 100\ntemperature: 329");
    if (!monitor->isVisible() || liveFps->text()!="59" || liveBattery->text()!="68 %" ||
        dimensions!="1080x2400" || temperature.isEmpty()) {
        QTimer::singleShot(0,this,[]{ QCoreApplication::exit(7); });
        return;
    }
    mirror.start(QCoreApplication::applicationFilePath(),{"--test-surface"});
    auto poll = new QTimer(this);
    connect(poll,&QTimer::timeout,this,[this,poll] {
        dock();
        if (!child) return;
        auto win = reinterpret_cast<HWND>(child);
        RECT parent{}, embedded{};
        auto host = reinterpret_cast<HWND>(surface->winId());
        GetClientRect(host,&parent);
        GetClientRect(win,&embedded);
        if (GetParent(win)!=host || !EqualRect(&parent,&embedded) || !parent.right) return;
        poll->stop();
        closeRenderer();
        QCoreApplication::exit(mirror.state()==QProcess::NotRunning && !child ? 0 : 6);
    });
    poll->start(200);
    QTimer::singleShot(15000,this,[]{ QCoreApplication::exit(5); });
}
#endif

void Home::showMetrics() {
    monitor->setVisible(gaming->isChecked() && !mini);
    gaming->setVisible(!mini);
    updateStats();
}

void Home::readBattery(const QString& output) {
    auto number = [&](QString key,int fallback) {
        auto m = QRegularExpression("(?m)^\\s*"+key+": *(-?[0-9]+)").match(output);
        bool valid = false;
        int value = m.captured(1).toInt(&valid);
        return valid ? value : fallback;
    };
    int charge = vy_charge(number("level",-1),number("scale",100));
    int temp = number("temperature",-999);
    battery = charge<0 ? QString() : QString::number(charge)+" %";
    temperature = vy_temp_valid(temp) ? QLocale().toString(temp/10.0,'f',1)+" °C" : QString();
    updateStats();
}

void Home::readLog(const QByteArray& data) {
    pendingLog.append(data);
    auto lines = pendingLog.split('\n');
    pendingLog = lines.takeLast().right(16384);
    static const QRegularExpression size(
        R"((?:Texture(?: \(D3D11VA\))?|Video size|New texture|Resizing texture)[^0-9\n]*(\d+x\d+))",
        QRegularExpression::CaseInsensitiveOption);
    for (const auto& bytes : lines) {
        auto line = QString::fromUtf8(bytes);
        if (active==Apple && line.contains("connection request from"))
            appleStatus->setText("Solicitud recibida. Confirma el código en el dispositivo si se solicita.");
        if (active!=Android) continue;
        auto m = size.match(line);
        if (m.hasMatch()) dimensions = m.captured(1);
        int sample = vy_observed_fps(reinterpret_cast<const unsigned char*>(bytes.constData()),size_t(bytes.size()));
        if (sample>=0) {
            fps = QString::number(sample);
            age = 0;
        }
        if (line.contains("INJECT_EVENTS") || line.contains("Could not inject",Qt::CaseInsensitive))
            diagnosis = "Android rechazó una entrada. Revisa Depuración USB (Ajustes de seguridad) en MIUI o prueba UHID al reconectar.";
        if (line.contains("uhid",Qt::CaseInsensitive) &&
            (line.contains("error",Qt::CaseInsensitive) || line.contains("failed",Qt::CaseInsensitive)))
            diagnosis = "No se pudo iniciar UHID. Prueba el método Estándar y revisa los permisos de control del teléfono.";
    }
    if (!diagnosis.isEmpty()) {
        warning->setText(diagnosis);
        warning->show();
        usbStatus->setText(diagnosis);
    }
    updateStats();
}
