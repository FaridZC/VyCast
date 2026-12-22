#pragma once
#include <QProcess>
#include <QStringList>

struct Profile {
    int height = 1080;
    int fps = 60;
    int bitrate = 16;
    bool audio = true;
    bool control = true;
    bool clipboard = false;
    bool screenOff = false;
    bool uhid = false;
};

QString libraryPath();
QString appTool(const QString& relative);
QString usbError(const QString& text);
int maxEdge(int height, const QString& wmSize);
QStringList androidArgs(Profile p, int edge, const QString& serial, const QString& recording);
QStringList airplayArgs(Profile p, const QString& pin, const QString& recording, bool compatibility = false);
void configureAirplay(QProcess& process);
void closeMobile(QProcess& process, bool apple);
