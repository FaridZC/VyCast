#pragma once
#include "mobile.h"
#include <QWidget>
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
protected:
    void closeEvent(QCloseEvent*) override;
private:
    enum Page { Connect, Files, Settings, Android, Apple };
    Player play;
    QStackedWidget* pages;
    QList<QPushButton*> nav;
    QLabel *quality, *folderLabel, *fileStatus, *usbStatus, *appleStatus, *code;
    QCheckBox *audio, *control, *recordUsb, *recordApple;
    QComboBox *resolution, *rate, *bitrate;
    QPushButton *scan, *usbStart, *appleStart, *push, *pull;
    QListWidget* recent;
    QProcess mirror, adb;
    QString serial, wmSize, recordName, sessionFolder;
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
    void adbCommand(QStringList args, std::function<void(bool, QString)> result, int timeout = 12000);
    void transfer(bool send);
    void updateActions();
    void start(bool apple);
    bool stop();
    Profile profile() const;
};
