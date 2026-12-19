#include "home.h"
#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSettings>
#include <QStandardPaths>
#include <QStackedWidget>
#include <QTimer>
#include <QUrl>
#include <QUuid>
#include <QVBoxLayout>

namespace {
enum Symbol { Brand, Cast, Folder, Tune, Phone, Tablet, Play, Arrow };

QIcon icon(Symbol kind, QColor ink = QColor("#34495c")) {
    QPixmap pm(96, 96);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(4, 4);
    p.setPen(QPen(ink, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    switch (kind) {
    case Brand:
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#107a64"));
        p.drawRoundedRect(0,0,24,24,7,7);
        p.setPen(QPen(Qt::white, 2.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPolyline(QPolygonF{{5,7},{11,17},{17,7}});
        p.setPen(QPen(QColor("#86f8ca"), 2.6, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(16,16,19,11);
        break;
    case Cast:
        p.drawRoundedRect(2,4,20,14,2,2);
        p.setBrush(ink);
        p.drawPolygon(QPolygonF{{12,14},{6,21},{18,21}});
        break;
    case Folder:
        p.drawPolygon(QPolygonF{{2,5},{9,5},{12,8},{22,8},{22,20},{2,20}});
        p.drawLine(2,11,22,11);
        break;
    case Tune:
        for (int y : {5,12,19}) {
            int x = y == 12 ? 16 : 8;
            p.drawLine(3,y,x-3,y);
            p.drawLine(x+3,y,21,y);
            p.drawEllipse(QPoint(x,y),2,2);
        }
        break;
    case Phone:
        p.drawRoundedRect(6,2,12,20,2,2);
        p.drawPoint(12,5);
        p.drawLine(11,19,13,19);
        break;
    case Tablet:
        p.drawRoundedRect(2,4,20,16,2,2);
        p.drawLine(10,17,14,17);
        break;
    case Play:
        p.drawEllipse(2,2,20,20);
        p.drawPolygon(QPolygonF{{10,8},{16,12},{10,16}});
        break;
    case Arrow:
        p.drawLine(4,12,20,12);
        p.drawPolyline(QPolygonF{{14,6},{20,12},{14,18}});
        break;
    }
    p.end();
    return QIcon(pm);
}

QLabel* label(QString text, QString style = {}) {
    auto item = new QLabel(text);
    item->setTextFormat(Qt::PlainText);
    item->setObjectName(style);
    item->setWordWrap(true);
    return item;
}

QPushButton* button(QString text, QString style = {}) {
    auto item = new QPushButton(text);
    item->setObjectName(style);
    item->setCursor(Qt::PointingHandCursor);
    item->setMinimumHeight(40);
    return item;
}

QWidget* panel(QString style = "panel") {
    auto item = new QWidget;
    item->setObjectName(style);
    item->setAttribute(Qt::WA_StyledBackground);
    return item;
}

QHBoxLayout* row(QVBoxLayout* parent, int gap = 12) {
    auto layout = new QHBoxLayout;
    layout->setSpacing(gap);
    parent->addLayout(layout);
    return layout;
}

QString uniqueName(QString prefix) {
    return prefix + QDateTime::currentDateTime().toString("-yyyyMMdd-HHmmss-")
         + QUuid::createUuid().toString(QUuid::Id128).left(6);
}

void openFolder() {
    if (!QDir().mkpath(libraryPath()) || !QDesktopServices::openUrl(QUrl::fromLocalFile(libraryPath())))
        QMessageBox::warning(nullptr, "Archivos", "No se pudo abrir la carpeta. Elige otra en Configuración.");
}
} // namespace

Home::Home(Player player) : play(std::move(player)) {
    setWindowTitle("VyCast");
    setWindowIcon(icon(Brand));
    setMinimumSize(800, 540);
    resize(984, 636);
    setStyleSheet(R"(
        QWidget { color:#1b2b3c; font:14px "Segoe UI"; }
        Home, QStackedWidget, QScrollArea, QWidget#page { background:#f5f7f9; border:0; }
        QWidget#rail { background:white; border-right:1px solid #e1e7ec; }
        QWidget#panel, QPushButton#device { background:white; border:1px solid #dce4e9; border-radius:16px; }
        QLabel { background:transparent; border:none; }
        QLabel#brand { font:bold 23px "Segoe UI"; }
        QLabel#title { font:bold 30px "Segoe UI"; }
        QLabel#name { font:bold 19px "Segoe UI"; }
        QLabel#quiet { color:#53667a; }
        QLabel#small { font:12px "Segoe UI"; color:#62758a; }
        QLabel#tag { font:bold 12px "Segoe UI"; color:#10735e; }
        QLabel#code { font:bold 26px "Segoe UI"; color:#10735e; }
        QPushButton { background:white; border:1px solid #d4dfe6; padding:6px 15px; border-radius:10px; font-weight:600; }
        QPushButton:hover, QPushButton#device:hover { background:#f1fcf7; border-color:#3c9c86; }
        QPushButton:focus { border:2px solid #339982; }
        QPushButton#primary { color:white; background:#107a64; border:0; }
        QPushButton#primary:hover { background:#075e4a; }
        QPushButton#nav { text-align:left; background:transparent; border:0; color:#475c71; padding:9px 12px; }
        QPushButton#nav:checked { background:#e3f5ee; color:#09674f; }
        QPushButton#nav:hover { background:#edf4f4; }
        QPushButton:disabled, QPushButton#primary:disabled { color:#7d8994; background:#e4e9ec; }
        QPushButton#device:disabled { background:#edf1f4; }
        QComboBox, QListWidget { background:white; border:1px solid #dbe2e9; border-radius:9px; padding:8px 12px; }
        QListWidget::item { padding:10px 5px; }
        QListWidget::item:selected { background:#e1f4ec; color:#0f6953; }
        QComboBox::drop-down { border:none; width:24px; }
        QCheckBox { spacing:10px; padding:3px; }
        QToolTip { background:white; color:#1b2b3c; }
    )");
    auto main = new QHBoxLayout(this);
    main->setContentsMargins(0,0,0,0);
    main->setSpacing(0);
    auto rail = panel("rail");
    rail->setFixedWidth(204);
    auto left = new QVBoxLayout(rail);
    left->setContentsMargins(16,30,16,23);
    left->setSpacing(7);
    auto header = row(left, 10);
    header->addSpacing(3);
    auto logo = label("");
    logo->setPixmap(icon(Brand).pixmap(34,34));
    header->addWidget(logo);
    header->addWidget(label("VyCast","brand"),1);
    left->addSpacing(38);
    for (auto title : {"Conexión","Archivos","Configuración"}) {
        int i = int(nav.size());
        auto item = button("  " + QString(title), "nav");
        item->setIcon(icon(Symbol(Cast+i)));
        item->setIconSize({20,20});
        item->setCheckable(true);
        nav << item;
        left->addWidget(item);
        connect(item, &QPushButton::clicked, this, [this,i]{ go(Page(i)); });
    }
    left->addStretch();
    quality = label("", "tag");
    left->addWidget(quality);
    left->addWidget(label("VyCast  0.2   /   Windows","small"));
    pages = new QStackedWidget;
    main->addWidget(rail);
    main->addWidget(pages,1);
    buildConnect();
    buildFiles();
    buildSettings();
    buildMobile(false);
    buildMobile(true);
    go(Connect);

    mirror.setProcessChannelMode(QProcess::MergedChannels);
    connect(&mirror, &QProcess::readyReadStandardOutput, this, [this] {
        auto line = QString::fromUtf8(mirror.readAllStandardOutput());
        if (active == Apple && line.contains("connection request from"))
            appleStatus->setText("Solicitud recibida. Confirma el código en el dispositivo si se solicita.");
        if (active == Android && line.contains("Texture:"))
            usbStatus->setText("Pantalla abierta en VyCast · Android. Cierra esa ventana para terminar.");
    });
    auto ended = [this](bool failed) {
        bool apple = active == Apple;
        auto status = apple ? appleStatus : usbStatus;
        QString note = "Sesión finalizada.";
        if (failed && !stopping)
            note = apple ? "No se pudo iniciar AirPlay. Cierra otros receptores, revisa la red privada y prueba sin audio."
                         : "No se pudo mantener la conexión. Desbloquea el teléfono, revisa el cable o prueba a 720p sin audio.";
        if (!recordName.isEmpty()) {
            auto list = QDir(sessionFolder).entryInfoList({recordName + "*.mkv", recordName + "*.mp4"}, QDir::Files);
            note += !list.isEmpty() && list.first().size() > 0
                  ? " Revisa la grabación en Archivos." : " No se recibió una grabación.";
        }
        status->setText(note);
        code->clear();
        code->hide();
        active = -1;
        recordName.clear();
        updateActions();
        if (pages->currentIndex() == Files) refresh();
    };
    connect(&mirror, &QProcess::finished, this, [ended](int result, QProcess::ExitStatus how) {
        ended(result != 0 || how != QProcess::NormalExit);
    });
    connect(&mirror, &QProcess::errorOccurred, this, [this, ended](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            auto status = active == Apple ? appleStatus : usbStatus;
            ended(true);
            status->setText("Falta el receptor. Extrae todo el ZIP de VyCast antes de abrir el programa.");
        }
    });
}

QVBoxLayout* Home::page(const QString& title, const QString& subtitle) {
    auto scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    auto canvas = panel("page");
    auto layout = new QVBoxLayout(canvas);
    layout->setContentsMargins(38,38,38,34);
    layout->setSpacing(14);
    layout->addWidget(label(title,"title"));
    layout->addWidget(label(subtitle,"quiet"));
    layout->addSpacing(12);
    scroll->setWidget(canvas);
    pages->addWidget(scroll);
    return layout;
}

void Home::buildConnect() {
    auto body = page("Duplicar pantalla", "Elige tu dispositivo para empezar. La imagen se abrirá en otra ventana.");
    auto cards = row(body,18);
    for (bool apple : {false,true}) {
        auto card = button("", "device");
        card->setAccessibleName(apple ? "Conectar iPhone o iPad" : "Conectar Android");
        card->setMinimumHeight(208);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        auto layout = new QVBoxLayout(card);
        layout->setContentsMargins(23,23,23,23);
        auto badge = label("");
        badge->setFixedSize(52,52);
        badge->setAlignment(Qt::AlignCenter);
        badge->setStyleSheet(apple ? "background:#e9efff;border-radius:15px;" : "background:#e1f7ed;border-radius:15px;");
        badge->setPixmap(icon(apple ? Tablet : Phone, apple ? "#3c5cb2" : "#107a64").pixmap(31,31));
        layout->addWidget(badge);
        layout->addSpacing(14);
        layout->addWidget(label(apple ? "iPhone o iPad" : "Android", "name"));
        layout->addWidget(label(apple ? "AirPlay por Wi-Fi" : "Conexión por USB", "quiet"));
        layout->addStretch();
        auto action = row(layout);
        action->addWidget(label(apple ? "Configurar AirPlay" : "Buscar dispositivo", "tag"));
        action->addStretch();
        auto arrow = label("");
        arrow->setPixmap(icon(Arrow,"#107a64").pixmap(20,20));
        action->addWidget(arrow);
        for (auto child : card->findChildren<QLabel*>()) child->setAttribute(Qt::WA_TransparentForMouseEvents);
        cards->addWidget(card,1);
        connect(card, &QPushButton::clicked, this, [this,apple]{ go(apple ? Apple : Android); });
    }
    body->addSpacing(6);
    auto demo = panel();
    auto line = new QHBoxLayout(demo);
    line->setContentsMargins(21,17,18,17);
    line->setSpacing(14);
    auto playIcon = label("");
    playIcon->setPixmap(icon(Play, "#107a64").pixmap(28,28));
    line->addWidget(playIcon);
    auto intro = new QVBoxLayout;
    intro->addWidget(label("Prueba sin teléfono"));
    intro->addWidget(label("Vídeo de ejemplo en 1080p a 60 FPS", "small"));
    line->addLayout(intro,1);
    auto test = button("Ver demo");
    line->addWidget(test);
    body->addWidget(demo);
    connect(test, &QPushButton::clicked, this, [this] { play(appTool("demo.mkv")); });
    body->addStretch(2);
}

void Home::buildSettings() {
    auto body = page("Configuración", "Los cambios se guardan automáticamente y se aplican a la próxima conexión.");
    auto box = panel();
    auto options = new QVBoxLayout(box);
    options->setContentsMargins(20,16,20,16);
    options->setSpacing(10);
    auto combo = [&](QString title, QString key, QStringList values) {
        auto line = row(options);
        auto choice = new QComboBox;
        choice->addItems(values);
        choice->setCurrentIndex(qBound(0, QSettings().value(key,0).toInt(), int(values.size()-1)));
        line->addWidget(label(title),1);
        line->addWidget(choice);
        connect(choice, &QComboBox::currentIndexChanged, this, [this,key](int index) {
            QSettings().setValue(key,index);
            updateActions();
        });
        return choice;
    };
    resolution = combo("Resolución objetivo", "resolution", {"1080p · Full HD","720p · HD"});
    rate = combo("Frecuencia máxima", "rate", {"60 FPS","30 FPS"});
    bitrate = combo("Calidad de Android", "bitrate", {"16 Mbps","8 Mbps","24 Mbps"});
    auto toggle = [&](QString text, QString key) {
        auto option = new QCheckBox(text);
        option->setChecked(QSettings().value(key,true).toBool());
        options->addWidget(option);
        connect(option, &QCheckBox::toggled, this, [key](bool on) { QSettings().setValue(key,on); });
        return option;
    };
    audio = toggle("Recibir audio del móvil", "audio");
    control = toggle("Controlar Android con teclado y ratón", "control");
    body->addWidget(box);
    body->addWidget(label("El móvil decide la calidad final. Android conserva la proporción de pantalla y toma como referencia su lado corto.", "quiet"));
    auto path = row(body);
    folderLabel = label(QDir::toNativeSeparators(libraryPath()),"quiet");
    folderLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    path->addWidget(folderLabel,1);
    auto browse = button("Cambiar carpeta");
    path->addWidget(browse);
    connect(browse,&QPushButton::clicked,this,[this] {
        auto dir = QFileDialog::getExistingDirectory(this,"Carpeta de grabaciones y capturas",libraryPath());
        if (dir.isEmpty()) return;
        if (!QFileInfo(dir).isWritable()) {
            QMessageBox::warning(this,"Carpeta","Selecciona una carpeta con permiso de escritura.");
            return;
        }
        QSettings().setValue("directory",dir);
        folderLabel->setText(QDir::toNativeSeparators(dir));
    });
    body->addStretch();
}

Profile Home::profile() const {
    return {resolution->currentIndex() ? 720 : 1080, rate->currentIndex() ? 30 : 60,
            bitrate->currentText().section(' ',0,0).toInt(), audio->isChecked(), control->isChecked()};
}

void Home::buildFiles() {
    auto body = page("Archivos", "Grabaciones y capturas guardadas en este PC. Haz doble clic para abrirlas.");
    auto buttons = row(body);
    auto browse = button("Abrir carpeta","primary");
    auto file = button("Abrir MKV");
    auto update = button("Actualizar");
    buttons->addWidget(browse);
    buttons->addWidget(file);
    buttons->addWidget(update);
    buttons->addStretch();
    connect(browse,&QPushButton::clicked,this,openFolder);
    connect(update,&QPushButton::clicked,this,&Home::refresh);
    connect(file,&QPushButton::clicked,this,[this] {
        auto source = QFileDialog::getOpenFileName(this,"Abrir vídeo",libraryPath(),"Vídeo (*.mkv)");
        if (!source.isEmpty()) play(source);
    });
    recent = new QListWidget;
    recent->setMinimumHeight(120);
    body->addWidget(recent,1);
    connect(recent,&QListWidget::itemActivated,this,[this](QListWidgetItem* item) {
        auto path = item->data(Qt::UserRole).toString();
        if (path.isEmpty()) return;
        if (path.endsWith(".mkv",Qt::CaseInsensitive)) play(path);
        else if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path))) fileStatus->setText("Windows no pudo abrir este archivo.");
    });
    body->addWidget(label("Descargas de Android","name"));
    fileStatus = label("Busca tu Android por USB en Conexión antes de transferir archivos.","quiet");
    body->addWidget(fileStatus);
    auto actions = row(body);
    push = button("Enviar al móvil");
    pull = button("Guardar en el PC");
    actions->addWidget(push);
    actions->addWidget(pull);
    actions->addStretch();
    connect(push,&QPushButton::clicked,this,[this] { transfer(true); });
    connect(pull,&QPushButton::clicked,this,[this] { transfer(false); });
}

void Home::refresh() {
    recent->clear();
    auto files = QDir(libraryPath()).entryInfoList({"*.mkv","*.png","*.mp4"},QDir::Files | QDir::NoSymLinks,QDir::Time);
    for (const auto& f : files) {
        auto item = new QListWidgetItem(f.fileName() + "     ·     " + QLocale().formattedDataSize(f.size()),recent);
        item->setData(Qt::UserRole,f.absoluteFilePath());
    }
    if (!recent->count()) {
        auto empty = new QListWidgetItem("Aquí aparecerán tus grabaciones y capturas.",recent);
        empty->setFlags(Qt::NoItemFlags);
    }
}

void Home::buildMobile(bool apple) {
    auto body = page(apple ? "iPhone o iPad" : "Android",
        apple ? "AirPlay por Wi-Fi   /   Imagen y sonido, sin control remoto"
              : "USB   /   Imagen y control desde el PC. Audio a partir de Android 11.");
    auto box = panel();
    auto guide = new QVBoxLayout(box);
    guide->setContentsMargins(22,20,22,20);
    guide->setSpacing(16);
    QStringList steps = apple ? QStringList{
        "Conecta ambos equipos a la misma red privada. Evita las redes de invitados.",
        "Pulsa Activar AirPlay. Si Windows pide permiso para UxPlay, permite solo redes privadas.",
        "En el Centro de control, pulsa Duplicar pantalla y elige VyCast. Introduce el código si se solicita."
    } : QStringList{
        "En Ajustes → Acerca del teléfono, toca siete veces Número de compilación para activar las opciones de desarrollador.",
        "Activa Depuración USB en esas opciones. Conecta el móvil con un cable de datos y desbloquéalo.",
        "Acepta la autorización solo si reconoces este PC. Pulsa Volver a buscar y después Duplicar pantalla."
    };
    int i = 0;
    for (auto text : steps) {
        auto line = row(guide);
        auto number = label(QString::number(++i),"tag");
        number->setAlignment(Qt::AlignCenter);
        number->setFixedSize(28,28);
        number->setStyleSheet("background:#e4f5ef;border-radius:14px;");
        line->addWidget(number);
        line->addWidget(label(text),1);
    }
    body->addWidget(box);
    auto rec = new QCheckBox(apple ? "Grabar en el PC desde la conexión (MP4)" : "Grabar en el PC desde la conexión (MKV)");
    body->addWidget(rec);
    auto status = label(apple ? "Activa el receptor solo mientras lo uses." : "Buscando dispositivo…","quiet");
    if (apple) {
        code = label("","code");
        code->hide();
        body->addWidget(code);
    }
    body->addWidget(status);
    body->addStretch();
    auto actions = row(body);
    auto startButton = button("", "primary");
    if (apple) {
        appleStart = startButton;
        appleStatus = status;
        recordApple = rec;
    } else {
        usbStart = startButton;
        usbStatus = status;
        recordUsb = rec;
        scan = button("Volver a buscar");
        connect(scan,&QPushButton::clicked,this,&Home::search);
        actions->addWidget(scan);
    }
    actions->addWidget(startButton);
    actions->addStretch();
    auto back = button("Volver");
    actions->addWidget(back);
    connect(back,&QPushButton::clicked,this,[this] {
        if (active == -1 || stop()) go(Connect);
    });
    connect(startButton,&QPushButton::clicked,this,[this,apple] {
        if (active != -1) stop();
        else start(apple);
    });
}

void Home::go(Page page) {
    if (page == Connect && active != -1) page = Page(active);
    for (int i = 0; i < nav.size(); ++i)
        nav[i]->setChecked(i == (page >= Android ? Connect : page));
    pages->setCurrentIndex(page);
    if (page == Files) refresh();
    if (page == Android && active == -1 && adb.state() == QProcess::NotRunning) search();
    updateActions();
}

void Home::updateActions() {
    auto p = profile();
    quality->setText(QString("Objetivo   %1p · %2 FPS").arg(p.height).arg(p.fps));
    bool free = adb.state() == QProcess::NotRunning;
    bool phone = !serial.isEmpty() && free;
    push->setEnabled(phone);
    pull->setEnabled(phone);
    scan->setEnabled(free && active == -1);
    recordUsb->setEnabled(active == -1);
    recordApple->setEnabled(active == -1);
    usbStart->setEnabled(active == Android || (phone && active == -1));
    usbStart->setText(active == Android ? "Finalizar sesión" : "Duplicar pantalla");
    appleStart->setText(active == Apple ? "Desactivar AirPlay" : "Activar AirPlay");
    appleStart->setEnabled(active != Android);
}

void Home::adbCommand(QStringList args, std::function<void(bool, QString)> result, int timeout) {
    if (adb.state() != QProcess::NotRunning) return;
    adb.disconnect(this);
    auto timer = new QTimer(&adb);
    timer->setSingleShot(true);
    connect(timer,&QTimer::timeout,&adb,&QProcess::kill);
    auto done = [this,timer,result](bool ok, QString output) {
        timer->stop();
        timer->deleteLater();
        result(ok,output.trimmed());
        updateActions();
    };
    connect(&adb,&QProcess::finished,this,[this,done](int exitCode,QProcess::ExitStatus status) {
        bool ok = exitCode == 0 && status == QProcess::NormalExit;
        done(ok,QString::fromUtf8(ok ? adb.readAllStandardOutput() : adb.readAllStandardError()));
    });
    connect(&adb,&QProcess::errorOccurred,this,[done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) done(false,"missing-adb");
    });
    timer->start(timeout);
    adb.start(appTool("android/adb.exe"),args);
    updateActions();
}

void Home::search() {
    serial.clear();
    usbStatus->setText("Buscando un Android autorizado por USB…");
    fileStatus->setText("Busca un dispositivo autorizado en Conexión → Android.");
    adbCommand({"-d","get-serialno"},[this](bool ok,QString id) {
        if (!ok || id == "unknown" || !QRegularExpression("^[a-zA-Z0-9._:-]{1,160}$").match(id).hasMatch()) {
            usbStatus->setText(id == "missing-adb" ? "Falta ADB. Extrae el ZIP completo de VyCast." : usbError(id));
            return;
        }
        adbCommand({"-s",id,"shell","getprop","ro.product.model"},[this,id](bool ready,QString model) {
            if (!ready) {
                usbStatus->setText(usbError(model));
                return;
            }
            adbCommand({"-s",id,"shell","wm","size"},[this,id,model](bool valid,QString size) {
                serial = id;
                wmSize = valid ? size : QString();
                auto name = model.isEmpty() ? QString("Android") : model.left(64);
                usbStatus->setText(name + " • Listo para duplicar. Puedes desactivar la depuración USB cuando termines.");
                fileStatus->setText(name + " • Transfiere un archivo de la carpeta Download por USB.");
            });
        });
    });
}

void Home::transfer(bool send) {
    if (serial.isEmpty()) return;
    auto finished = [this](bool ok,QString) {
        fileStatus->setText(ok ? "Transferencia completada." : "No se completó la transferencia. Comprueba la conexión y los permisos.");
        refresh();
    };
    if (send) {
        auto file = QFileDialog::getOpenFileName(this,"Enviar a Descargas");
        if (file.isEmpty()) return;
        // Always use a fresh destination to avoid replacing a phone file.
        auto name = uniqueName("VyCast") + "-" + QFileInfo(file).fileName();
        fileStatus->setText("Enviando a Descargas…");
        adbCommand({"-s",serial,"push",file,"/sdcard/Download/" + name},finished,1800000);
    } else {
        fileStatus->setText("Leyendo Descargas…");
        adbCommand({"-s",serial,"shell","ls","-1p","/sdcard/Download/"},[this,finished](bool ok,QString output) {
            QStringList names;
            for (QString name : output.split('\n',Qt::SkipEmptyParts)) {
                name = name.trimmed();
                if (!name.isEmpty() && !name.contains('/') && !name.contains('\\') && name != ".." && name != ".")
                    names.append(name);
            }
            if (!ok || names.isEmpty()) {
                fileStatus->setText(ok ? "No hay archivos en Descargas." : "No se pudo leer la carpeta Descargas.");
                return;
            }
            auto name = QInputDialog::getItem(this,"Descargas de Android","Archivo para copiar",names,0,false);
            fileStatus->setText("Selecciona una transferencia.");
            if (name.isEmpty()) return;
            auto path = QFileDialog::getSaveFileName(this,"Guardar en el PC",QDir(libraryPath()).filePath(name));
            if (path.isEmpty()) return;
            fileStatus->setText("Copiando al PC…");
            adbCommand({"-s",serial,"pull","/sdcard/Download/" + name,path},finished,1800000);
        });
    }
}

void Home::start(bool apple) {
    bool record = (apple ? recordApple : recordUsb)->isChecked();
    auto status = apple ? appleStatus : usbStatus;
    sessionFolder = libraryPath();
    if (record && (!QDir().mkpath(sessionFolder) || !QFileInfo(sessionFolder).isWritable())) {
        status->setText("No se puede guardar aquí. Elige otra carpeta en Configuración.");
        return;
    }
    recordName = record ? uniqueName(apple ? "AirPlay" : "Android") : QString();
    active = apple ? Apple : Android;
    stopping = false;
    updateActions();
    mirror.setWorkingDirectory(record ? sessionFolder : QCoreApplication::applicationDirPath());
    if (apple) {
        configureAirplay(mirror);
        auto pin = QString::number(QRandomGenerator::system()->bounded(1000,10000));
        code->setText("Código    " + pin);
        code->show();
        appleStatus->setText("Selecciona VyCast en Duplicar pantalla. Para terminar, detén primero la duplicación en el móvil.");
        mirror.start(appTool("airplay/bin/uxplay.exe"),airplayArgs(profile(),pin,recordName));
    } else {
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert("ADB",QDir::toNativeSeparators(appTool("android/adb.exe")));
        env.insert("SCRCPY_SERVER_PATH",QDir::toNativeSeparators(appTool("android/scrcpy-server")));
        mirror.setProcessEnvironment(env);
#ifdef Q_OS_WIN
        mirror.setCreateProcessArgumentsModifier({});
#endif
        usbStatus->setText("Iniciando Android en otra ventana. Ciérrala para terminar.");
        mirror.start(appTool("android/scrcpy.exe"),androidArgs(profile(),maxEdge(profile().height,wmSize),serial,recordName));
    }
}

bool Home::stop() {
    if (active == -1) return true;
    if (!recordName.isEmpty() && QMessageBox::question(this,"Finalizar grabación",
            active == Apple ? "Detén primero la duplicación en el iPhone o iPad para cerrar el MP4. ¿Desactivar AirPlay?"
                            : "¿Finalizar la sesión y cerrar la grabación de Android?") != QMessageBox::Yes)
        return false;
    stopping = true;
    closeMobile(mirror,active == Apple);
    return true;
}

void Home::closeEvent(QCloseEvent* event) {
    if (adb.state() != QProcess::NotRunning && !serial.isEmpty() &&
        QMessageBox::question(this,"Transferencia activa","¿Interrumpir la transferencia y cerrar VyCast?") != QMessageBox::Yes) {
        event->ignore();
        return;
    }
    if (!stop()) event->ignore();
    else {
        for (auto window : QApplication::topLevelWidgets())
            if (window != this && window->testAttribute(Qt::WA_DeleteOnClose)) window->close();
    }
}

Home::~Home() {
    adb.disconnect(this);
    mirror.disconnect(this);
    if (adb.state() != QProcess::NotRunning) {
        adb.kill();
        adb.waitForFinished(1500);
    }
    closeMobile(mirror,active == Apple);
}
