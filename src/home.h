#pragma once
#include "mobile.h"
#include <QWidget>
#include <QElapsedTimer>
#include <functional>

class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QStackedWidget;
class QListWidget;
class QVBoxLayout;

class Home : public QWidget {
public:
    using Player = std::function<void(const QString&)>;
    explicit Home(Player player);
    ~Home() override;
    void checkStage();
    void checkAirplay(bool compatibility);
protected:
    void closeEvent(QCloseEvent*) override;
private:
    enum Page { Connect, Files, Settings, Android, Apple, Stage, Gallery, Tools };
    Player play;
    QWidget *rail, *surface, *controls;
    QLabel *sessionText, *hint, *stats, *brand, *version;
    QComboBox *theme, *preset;
    QCheckBox *screenOff, *clipboard, *embed;
    QTimer* watch;
    QComboBox* inputMode;
    QPushButton* gaming;
    QWidget* monitor;
    QLabel *liveFps, *liveBattery, *liveTemp, *liveSize, *liveLink, *liveProfile, *warning;
    QString temperature, diagnosis;
    Profile running;
    QByteArray pendingLog;
    int age = 0;
    void readLog(const QByteArray& data);
    void readBattery(const QString& output);
    void showMetrics();
    quintptr child = 0;
    int idle = 0, ticks = 0;
    bool mini = false, external = false;
    QByteArray previousGeometry;
    QPoint previousMouse;
    QString battery, dimensions, fps, baseStyle;
    void buildStage();
    void buildTools();
    void toolsPage();
    void dock();
    void closeRenderer();
    void updateStats();
    void setMini(bool);
    void applyTheme();
    void cycleTheme();
    void wireless(bool pair);
    QStackedWidget* pages;
    QList<QPushButton*> nav;
    QLabel *quality, *folderLabel, *fileStatus, *usbStatus, *appleStatus, *code;
    QCheckBox *audio, *control, *recordUsb, *recordApple;
    QComboBox *resolution, *rate, *bitrate;
    QPushButton *scan, *usbStart, *appleStart, *push, *pull;
    QListWidget* recent;
    QProcess mirror, adb;
    QString serial, lastAndroid, wmSize, recordName, sessionFolder;
    bool stopping = false;
    int active = -1;
    void go(Page page);
    void buildConnect();
    void buildFiles();
    void buildSettings();
    void buildMobile(bool apple);
    QVBoxLayout* page(const QString& title, const QString& subtitle);
    void refresh();
    void search();
    void identify(QString id);
    void adbCommand(QStringList args, std::function<void(bool, QString)> result, int timeout = 12000);
    void transfer(bool send);
    void updateActions();
    void start(bool apple);
    QCheckBox* compatibleApple;
    QElapsedTimer startup;
    bool compatibility = false, clientSeen = false, listening = false;
    QString pin, airplayIssue;
    void launchAirplay();
    void airplayLine(const QString& line);
    bool stop();
    Profile profile() const;
};
