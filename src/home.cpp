#include "home.h"
#include <QStyleHints>
#include <QShortcut>
#include <QLineEdit>
#include <QFile>
#include <QHostAddress>
extern "C" int vy_airplay_retry(qint64,int,int,int,int);
extern "C" unsigned vy_bitrate(int);
extern "C" int vy_height(int,int);
extern "C" int vy_fps(int,int);
static const int navMap[] = {0,5,1,6,7,2};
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
    baseStyle = styleSheet();
    rail = panel("rail");
    rail->setFixedWidth(204);
    auto left = new QVBoxLayout(rail);
    left->setContentsMargins(16,30,16,23);
    left->setSpacing(7);
    auto header = row(left, 10);
    header->addSpacing(3);
    auto logo = label("");
    logo->setPixmap(icon(Brand).pixmap(34,34));
    header->addWidget(logo);
    brand = label("VyCast","brand");
    header->addWidget(brand,1);
    left->addSpacing(12);
    for (auto title : {"Conexión","Pantalla","Archivos","Galería","Herramientas","Configuración"}) {
        int i = int(nav.size());
        auto item = button("  " + QString(title), "nav");
        item->setToolTip(title);
        item->setAccessibleName(title);
        item->setIconSize({20,20});
        item->setCheckable(true);
        nav << item;
        left->addWidget(item);
        connect(item, &QPushButton::clicked, this, [this,i]{ go(Page(navMap[i])); });
    }
    left->addStretch();
    quality = label("", "tag");
    left->addWidget(quality);
    version = label("VyCast  0.3.2   /   Windows","small");
    left->addWidget(version);
    auto fold = button("‹  Contraer");
    left->addWidget(fold);
    connect(fold,&QPushButton::clicked,this,[this,fold] {
        bool small = rail->width()>100;
        rail->setFixedWidth(small ? 84 : 204);
        for (auto b : nav) b->setText(small ? "" : "  " + b->toolTip());
        for (auto l : {quality,brand,version}) l->setVisible(!small);
        fold->setText(small ? "›" : "‹  Contraer");
        QSettings().setValue("collapsed",small);
    });
    new QShortcut(QKeySequence("Ctrl+B"),this,[fold] { fold->click(); });
    if (QSettings().value("collapsed").toBool()) fold->click();
    pages = new QStackedWidget;
    main->addWidget(rail);
    main->addWidget(pages,1);
    buildConnect();
    buildFiles();
    buildSettings();
    buildMobile(false);
    buildMobile(true);
    buildStage();
    buildTools();
    applyTheme();
    connect(qApp->styleHints(),&QStyleHints::colorSchemeChanged,this,[this] { applyTheme(); });
    go(Connect);

    mirror.setProcessChannelMode(QProcess::MergedChannels);
    connect(&mirror, &QProcess::readyReadStandardOutput, this, [this] {
        readLog(mirror.readAllStandardOutput());
    });
    auto ended = [this](bool failed) {
        bool apple = active == Apple;
        auto status = apple ? appleStatus : usbStatus;
        QString note = "Sesión finalizada.";
        if (apple && !stopping)
            note = airplayIssue;
        else if (failed && !stopping)
            note = "No se pudo mantener la conexión. Desbloquea el teléfono, revisa el cable o prueba a 720p sin audio.";
        if (!recordName.isEmpty()) {
            auto list = QDir(sessionFolder).entryInfoList({recordName + "*.mkv", recordName + "*.mp4"}, QDir::Files);
            note += !list.isEmpty() && list.first().size() > 0
                  ? " Revisa la grabación en Archivos." : " No se recibió una grabación.";
        }
        status->setText(note);

        warning->hide();
        gaming->setChecked(false);
        monitor->hide();
        pin.clear();
        code->clear();
        code->hide();
        watch->stop();
        child = 0;
        setMini(false);
        if (isFullScreen()) { showNormal(); rail->show(); }
        sessionText->setText("Sin conexión");
        stats->clear();
        hint->setText(note);
        controls->show();
        active = -1;
        recordName.clear();
        updateActions();
        if (pages->currentIndex() == Gallery || pages->currentIndex()==Files) refresh();
        if (apple && !stopping) go(Apple);
        else if (pages->currentIndex()==Stage) go(Connect);
        if (!apple && !diagnosis.isEmpty()) {
            usbStatus->setText(diagnosis);
            QMessageBox::information(this,"Método de control",diagnosis);
        }
    };
    connect(&mirror, &QProcess::finished, this, [this, ended](int result, QProcess::ExitStatus how) {
        if (active == Apple && !stopping) {
            readLog(mirror.readAllStandardOutput() + "\n");
            if (vy_airplay_retry(startup.elapsed(),compatibility,clientSeen,!recordName.isEmpty(),stopping)) {
                compatibility = true;
                launchAirplay();
                return;
            }
            if (airplayIssue.isEmpty())
                airplayIssue = "Extrae el ZIP completo en una carpeta nueva y cierra otros receptores.";
            airplayIssue = QString("AirPlay se cerró (%1, 0x%2). ").arg(
                compatibility ? "compatible" : "normal").arg(quint32(result),8,16,QChar('0')) + airplayIssue;
        }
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
    auto body = page("Duplicar pantalla", "Elige un dispositivo para ver su pantalla en VyCast.");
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
        layout->addWidget(label(apple ? "AirPlay por Wi-Fi" : "USB o Wi-Fi", "quiet"));
        layout->addStretch();
        auto action = row(layout);
        action->addWidget(label(apple ? "Configurar AirPlay" : "Buscar dispositivo", "tag"));
        action->addStretch();
        auto arrow = label("");
        arrow->setPixmap(icon(Arrow,"#107a64").pixmap(20,20));
        action->addWidget(arrow);
        for (auto caption : card->findChildren<QLabel*>()) caption->setAttribute(Qt::WA_TransparentForMouseEvents);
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
    theme = combo("Apariencia","theme",{"Oscuro","Claro","Sistema"});
    connect(theme,&QComboBox::currentIndexChanged,this,[this]{ applyTheme(); });
    preset = combo("Perfil","preset",{"Personalizado","Ahorro","Equilibrado","Alta calidad","Gaming","Ultra"});
    resolution = combo("Resolución objetivo", "resolution", {"1080p · Full HD","720p · HD"});
    rate = combo("Frecuencia máxima", "rate", {"60 FPS","30 FPS","90 FPS","120 FPS"});
    bitrate = combo("Calidad de Android", "bitrate", {"16 Mbps","8 Mbps","24 Mbps"});
    auto toggle = [&](QString text, QString key) {
        auto option = new QCheckBox(text);
        option->setChecked(QSettings().value(key,key!="screenOff" && key!="clipboard").toBool());
        options->addWidget(option);
        connect(option, &QCheckBox::toggled, this, [key](bool on) { QSettings().setValue(key,on); });
        return option;
    };
    auto manual = [this] {
        for (auto b : {resolution,rate,bitrate}) b->setEnabled(preset->currentIndex()==0);
    };
    connect(preset,&QComboBox::currentIndexChanged,this,manual);
    manual();
    audio = toggle("Recibir audio del móvil", "audio");
    control = toggle("Controlar Android con teclado y ratón", "control");
    connect(control,&QCheckBox::toggled,this,[this]{ updateActions(); });
    screenOff = toggle("Apagar la pantalla física al iniciar Android", "screenOff");
    clipboard = toggle("Sincronizar el portapapeles con Android", "clipboard");
    embed = toggle("Integrar la duplicación en esta ventana", "embedded");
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
    int index = preset->currentIndex();
    Profile p{resolution->currentIndex() ? 720 : 1080, rate->currentText().section(' ',0,0).toInt(),
              bitrate->currentText().section(' ',0,0).toInt(), audio->isChecked(), control->isChecked(),
              clipboard->isChecked(),screenOff->isChecked()};
    if (index) {
        p.height = vy_height(index,p.height);
        p.fps = vy_fps(index,p.fps);
        p.bitrate = int(vy_bitrate(index));
    }
    p.uhid = inputMode->currentIndex()==1;
    return p;
}

void Home::buildTools() {
    auto library = page("Galería", "Grabaciones y capturas del PC. Haz doble clic para abrirlas.");
    auto buttons = row(library);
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
    library->addWidget(recent,1);
    connect(recent,&QListWidget::itemActivated,this,[this](QListWidgetItem* item) {
        auto path = item->data(Qt::UserRole).toString();
        if (path.isEmpty()) return;
        if (path.endsWith(".mkv",Qt::CaseInsensitive)) play(path);
        else if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path))) fileStatus->setText("Windows no pudo abrir este archivo.");
    });
    toolsPage();
}

void Home::buildFiles() {
    auto body = page("Archivos", "Transfiere archivos entre este PC y Descargas de Android.");
    auto files = panel();
    auto fileBox = new QVBoxLayout(files);
    fileBox->setContentsMargins(22,22,22,22);
    fileBox->addWidget(label("Descargas de Android","name"));
    fileStatus = label("Busca tu Android en Conexión antes de transferir archivos.","quiet");
    fileBox->addWidget(fileStatus);
    auto actions = row(fileBox);
    body->addWidget(files);
    auto showGallery = button("Ver grabaciones y capturas");
    body->addWidget(showGallery);
    connect(showGallery,&QPushButton::clicked,this,[this]{ go(Gallery); });
    body->addStretch();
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
              : "USB o Wi-Fi   /   Imagen y control desde el PC. Audio a partir de Android 11.");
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
        number->setStyleSheet("color:#10735e;background:#e4f5ef;border-radius:14px;");
        line->addWidget(number);
        line->addWidget(label(text),1);
    }
    body->addWidget(box);
    auto rec = new QCheckBox(apple ? "Grabar en el PC desde la conexión (MP4)" : "Grabar en el PC desde la conexión (MKV)");
    body->addWidget(rec);
    if (!apple) {
        auto input = row(body);
        input->addWidget(label("Método de control"),1);
        inputMode = new QComboBox;
        inputMode->addItems({"Estándar · SDK","Teclado y ratón físicos · UHID"});
        input->addWidget(inputMode);
        auto help = button("¿Solo ves imagen?");
        input->addWidget(help);
        connect(help,&QPushButton::clicked,this,[this] {
            QMessageBox::information(this,"Control en Android",
                "1. Activa el control de Android en Configuración.\n\n"
                "2. En algunos Xiaomi y Redmi, MIUI requiere Depuración USB (Ajustes de seguridad) en Opciones de desarrollador. Es un permiso adicional para simular entradas. Si confías en el PC y aceptas concederlo, activa la opción y reinicia el móvil.\n\n"
                "3. Como alternativa, prueba UHID al iniciar una sesión nueva. Simula periféricos físicos si el sistema lo admite. Pulsa Alt izquierdo para liberar el puntero.\n\n"
                "4. Si solo falla en el visor integrado, desactiva la integración en Configuración y vuelve a conectar.");
        });
        auto wifi = row(body);
        auto pair = button("Emparejar Wi-Fi");
        auto join = button("Conectar Wi-Fi");
        wifi->addWidget(pair);
        wifi->addWidget(join);
        wifi->addStretch();
        connect(pair,&QPushButton::clicked,this,[this] {wireless(true);});
        connect(join,&QPushButton::clicked,this,[this] {wireless(false);});
    }
    auto status = label(apple ? "Activa el receptor solo mientras lo uses." : "Buscando dispositivo…","quiet");
    if (apple) {
        compatibleApple = new QCheckBox("Modo compatible · vídeo por CPU y sin audio");
        body->addWidget(compatibleApple);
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
    if (page == Stage && active == -1) page = Connect;
    if (page != Stage && isFullScreen()) { showNormal(); rail->show(); }
    for (int i = 0; i < nav.size(); ++i)
        nav[i]->setChecked(navMap[i] == ((page == Android || page == Apple) ? Connect : page));
    pages->setCurrentIndex(page);
    if (page == Gallery) refresh();
    if (page == Android && active == -1 && !serial.contains(':') && adb.state() == QProcess::NotRunning) search();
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
    inputMode->setEnabled(active==-1 && control->isChecked());
    recordUsb->setEnabled(active == -1);
    recordApple->setEnabled(active == -1);
    usbStart->setEnabled(active == Android || (phone && active == -1));
    usbStart->setText(active == Android ? "Finalizar sesión" : "Duplicar pantalla");
    compatibleApple->setEnabled(active != Apple);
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
        identify(id);
    });
}

void Home::identify(QString id) {
        adbCommand({"-s",id,"shell","getprop","ro.product.model"},[this,id](bool ready,QString model) {
            if (!ready) {
                usbStatus->setText(usbError(model));
                return;
            }
            adbCommand({"-s",id,"shell","wm","size"},[this,id,model](bool valid,QString size) {
                if (id != lastAndroid) inputMode->setCurrentIndex(0);
                lastAndroid = id;
                serial = id;
                wmSize = valid ? size : QString();
                auto name = model.isEmpty() ? QString("Android") : model.left(64);
                bool miui = name.contains(QRegularExpression("Redmi|Xiaomi|Poco",QRegularExpression::CaseInsensitiveOption));
                usbStatus->setText(name + (miui ?
                    " • Si solo ves imagen, revisa los permisos de MIUI o prueba UHID. Pulsa «¿Solo ves imagen?» para ver los pasos." :
                    " • Listo para duplicar. Puedes desactivar la depuración USB cuando termines."));
                fileStatus->setText(name + " • Transfiere un archivo de la carpeta Download.");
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
    running = profile();
    pendingLog.clear();
    diagnosis.clear();
    warning->hide();
    temperature.clear();
    battery.clear(); dimensions.clear(); fps.clear();
    gaming->setChecked(preset->currentIndex()==4);
    showMetrics();
    if (!apple && (!running.control || running.uhid)) {
        warning->setText(!running.control ? "Solo imagen. Activa el control en Configuración antes de conectar." :
            "UHID activo. Pulsa Alt izquierdo para liberar el puntero.");
        warning->show();
    }
    ticks = idle = 0;
    external = !embed->isChecked();
    sessionText->setText(apple ? "AirPlay" : "Android");
    hint->setText("Iniciando…");
    updateStats();
    if (!external) go(Stage);
    if (!external || !apple) watch->start();
    mirror.setWorkingDirectory(record ? sessionFolder : QCoreApplication::applicationDirPath());
    if (apple) {
        pin = QString::number(QRandomGenerator::system()->bounded(1000,10000));
        compatibility = compatibleApple->isChecked();
        clientSeen = false;
        startup.start();
        launchAirplay();
    } else {
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert("ADB",QDir::toNativeSeparators(appTool("android/adb.exe")));
        env.insert("SCRCPY_SERVER_PATH",QDir::toNativeSeparators(appTool("android/scrcpy-server")));
        mirror.setStandardInputFile({});
        mirror.setProcessEnvironment(env);
#ifdef Q_OS_WIN
        mirror.setCreateProcessArgumentsModifier({});
#endif
        usbStatus->setText("Android iniciado. Pulsa Pantalla para volver al visor.");
        hint->setText("Esperando imagen de Android…");
        mirror.start(appTool("android/scrcpy.exe"),androidArgs(running,maxEdge(running.height,wmSize),serial,recordName));
    }
}

void Home::launchAirplay() {
    configureAirplay(mirror);
    mirror.setStandardInputFile(QProcess::nullDevice());
    if (recordName.isEmpty()) mirror.setWorkingDirectory(appTool("airplay/bin"));
    listening = false;
    pendingLog.clear();
    airplayIssue.clear();
    child = 0;
    code->setText("Código    " + pin);
    code->show();
    QString message = "Iniciando AirPlay…";
    if (compatibility) message += " Modo compatible · vídeo por CPU y sin audio.";
    appleStatus->setText(message);
    hint->setText(message + "\n\n" + code->text());
    mirror.start(appTool("airplay/bin/uxplay.exe"),airplayArgs(running,pin,recordName,compatibility));
}

void Home::airplayLine(const QString& line) {
    const auto lower = line.toLower();
    if (QCoreApplication::arguments().contains("--check-airplay") && !line.trimmed().isEmpty()) {
        QFile trace("airplay-events.txt");
        if (trace.open(QIODevice::Append)) {
            static const QRegularExpression words(
                R"(\b(uxplay|invalid|option|error|warning|failed|could|not|find|load|missing|required|plugin|element|gst[a-z]+|avdec_h264|audio|video|server|socket|wasapi|dnssd|library|bind|initialize|initialized|d3d11|renderer|h264|version|unknown|argument|file|access|denied|configuration|fatal|assertion|critical|no|unable|decoder|supported|network|windows|interface|port|address|unavailable|permission)\b)");
            auto it = words.globalMatch(lower);
            while (it.hasNext()) trace.write(it.next().captured().toLatin1()+" ");
            trace.write("\n");
        }
    }
    if (lower.contains("initialized server socket") || lower.contains("connection request from")) {
        listening = true;
        clientSeen |= lower.contains("connection request from");
        QString message = clientSeen ? "Solicitud recibida. Confirma el código en el dispositivo."
            : "Centro de control → Duplicar pantalla → VyCast. Usa la misma red privada.";
        if (compatibility) message += " Modo compatible · sin audio.";
        appleStatus->setText(message);
        hint->setText(message + "\n\n" + code->text());
        return;
    }
    // Retain only fixed advice, never log PINs, IP addresses or device names.
    if (lower.contains("dnssd") || lower.contains("mdns") || lower.contains("dns-sd") ||
        lower.contains("bind failed") || lower.contains("socket error"))
        airplayIssue = "Revisa la red privada, el permiso de UxPlay y otros receptores activos.";
    else if (lower.contains("wasapi") || lower.contains("audio renderer"))
        airplayIssue = "Revisa la salida de audio de Windows o activa el modo compatible.";
    else if (lower.contains("d3d") || lower.contains("video renderer"))
        airplayIssue = "Revisa el controlador gráfico de Windows y prueba el modo compatible.";
    else if (lower.contains("gstreamer") || lower.contains("plugin"))
        airplayIssue = "Revisa que el ZIP incluya la carpeta airplay/lib/gstreamer-1.0.";
}

void Home::checkAirplay(bool compatible) {
    compatibleApple->setChecked(compatible);
    recordApple->setChecked(false);
    start(true);
    QTimer::singleShot(12000,this,[this,compatible] {
        const int result = active != Apple ? 11 : !listening ? 12 :
            compatibility != compatible ? 13 : mirror.state()!=QProcess::Running ? 14 : 0;
        if (result) {
            QFile report("airplay-check.txt");
            if (report.open(QIODevice::WriteOnly | QIODevice::NewOnly))
                report.write(appleStatus->text().toUtf8());
        }
        stopping = true;
        closeRenderer();
        QCoreApplication::exit(result);
    });
}

bool Home::stop() {
    if (active == -1) return true;
    if (!recordName.isEmpty() && QMessageBox::question(this,"Finalizar grabación",
            active == Apple ? "Detén primero la duplicación en el iPhone o iPad para cerrar el MP4. ¿Desactivar AirPlay?"
                            : "¿Finalizar la sesión y cerrar la grabación de Android?") != QMessageBox::Yes)
        return false;
    stopping = true;
    closeRenderer();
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
    closeRenderer();
}

void Home::cycleTheme() {
    bool dark = theme->currentIndex()==0 || (theme->currentIndex()==2 &&
        qApp->styleHints()->colorScheme()==Qt::ColorScheme::Dark);
    theme->setCurrentIndex(dark ? 1 : 0);
}

void Home::applyTheme() {
    bool dark = theme->currentIndex()==0 || (theme->currentIndex()==2 &&
        qApp->styleHints()->colorScheme()==Qt::ColorScheme::Dark);
    auto sheet = baseStyle;
    if (dark) {
        const QMap<QString,QString> colors{
            {"white","#191f29"},{"#1b2b3c","#f5f7fc"},{"#f5f7f9","#0d1118"},
            {"#e1e7ec","#2b3641"},{"#dce4e9","#303b49"},{"#53667a","#bac7d8"},
            {"#62758a","#adbed2"},{"#10735e","#6ce6c5"},{"#d4dfe6","#384554"},
            {"#f1fcf7","#183f3c"},{"#475c71","#ced7e3"},{"#e3f5ee","#123c38"},
            {"#09674f","#70efd1"},{"#edf4f4","#273540"},{"#e4e9ec","#222831"},
            {"#7d8994","#8897aa"},{"#edf1f4","#212934"},{"#dbe2e9","#374452"},
            {"#e1f4ec","#204d45"},{"#0f6953","#a4fae8"}};
        for (auto i=colors.begin();i!=colors.end();++i) sheet.replace(i.key(),i.value());
        sheet += "QPushButton#primary {color:#ffffff;} QComboBox QAbstractItemView {background:#191f29;color:#fff;}";
    }
    setStyleSheet(sheet);
    const Symbol symbols[]{Cast,Folder,Tune,Phone,Tablet,Play,Arrow,Play};
    for(int i=0;i<nav.size();++i) nav[i]->setIcon(icon(symbols[navMap[i]],dark?"#9bdccb":"#34495c"));
}

void Home::wireless(bool pair) {
    if (active!=-1 || adb.state()!=QProcess::NotRunning) {
        usbStatus->setText("Espera a que termine la operación actual.");
        return;
    }
    auto addr = QInputDialog::getText(this,"Android 11 o superior",pair ?
        "Activa Depuración inalámbrica en una red privada.\nElige Vincular con código e introduce la IPv4 y el puerto de vinculación (IP:puerto)." :
        "En Depuración inalámbrica, introduce la IPv4 y el puerto de conexión (IP:puerto).\nEs diferente del puerto de vinculación.").trimmed();
    if (addr.isEmpty()) return;
    auto ip = QHostAddress(addr.section(':',0,0));
    bool valid = false;
    int port = addr.section(':',1,1).toInt(&valid);
    if (!valid || addr.count(':')!=1 || port<1 || port>65535 ||
        ip.protocol()!=QAbstractSocket::IPv4Protocol || !ip.isPrivateUse()) {
        usbStatus->setText("Introduce una IPv4 privada con puerto válido.");
        return;
    }
    addr = ip.toString()+":"+QString::number(port);
    QString pin;
    if (pair) {
        pin = QInputDialog::getText(this,"Vincular Android","Código de seis cifras",QLineEdit::Password);
        if (!QRegularExpression("^[0-9]{6}$").match(pin).hasMatch()) return;
    }
    serial.clear();
    usbStatus->setText("Conectando…");
    adbCommand({pair ? "pair" : "connect",addr},[this,pair,addr](bool ok,QString result) {
        if (pair) {
            usbStatus->setText(ok && result.contains("Successfully paired") ?
                "Vinculado. Pulsa Conectar Wi-Fi con el puerto de conexión." : "No se pudo vincular. Revisa el puerto y el código.");
        } else if (ok && result.contains("connected to")) {
            identify(addr);
        } else usbStatus->setText("Revisa la red, el puerto de conexión y el emparejamiento.");
    },30000);
    if (pair && adb.state()!=QProcess::NotRunning) {
        adb.write(pin.toUtf8()+"\n");
        adb.closeWriteChannel();
    }
}

void Home::toolsPage() {
    auto body = page("Herramientas","Gestiona los componentes y las versiones de prueba de VyCast.");
    for (auto entry : {qMakePair(QString("Android · scrcpy"),QString("android/scrcpy.exe")),
                       qMakePair(QString("AirPlay · UxPlay"),QString("airplay/bin/uxplay.exe"))}) {
        auto line = row(body);
        line->addWidget(label(entry.first),1);
        line->addWidget(label(QFile::exists(appTool(entry.second)) ? "Instalado" : "Falta el ejecutable","tag"));
    }
    auto build = label("Versión " + qApp->applicationVersion() + "   ·   Windows x64","quiet");
    body->addWidget(build);
    auto releases = button("Consultar versiones en GitHub");
    auto download = button("Descargar la última prueba","primary");
    body->addWidget(releases);
    body->addWidget(download);
    connect(releases,&QPushButton::clicked,this,[]{
        QDesktopServices::openUrl(QUrl("https://github.com/FaridZC/VyCast/releases"));
    });
    connect(download,&QPushButton::clicked,this,[]{
        QDesktopServices::openUrl(QUrl("https://github.com/FaridZC/VyCast/releases/download/preview/VyCast-Windows-x64.zip"));
    });
    body->addWidget(label("Descomprime el ZIP completo en una carpeta nueva. La instalación es manual.","quiet"));
    body->addStretch();
}
