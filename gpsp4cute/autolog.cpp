#include "autolog.h"

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QMutex>
#include <QMutexLocker>
#include <QTextStream>
#include <QtGlobal>

static QMutex g_logMutex;
static QString g_logPath;

static void gpspQtMessageHandler(QtMsgType type, const char *message)
{
    QString level;
    switch (type) {
    case QtDebugMsg: level = "DEBUG"; break;
    case QtWarningMsg: level = "WARNING"; break;
    case QtCriticalMsg: level = "CRITICAL"; break;
    case QtFatalMsg: level = "FATAL"; break;
    }
    gpspLog(QString("QT/%1: %2").arg(level, QString::fromLocal8Bit(message)));
}

void gpspLogInit()
{
    { QMutexLocker lock(&g_logMutex);
    const QString directory = "E:/gpSP4Cute/logs";
    QDir dir;
    if (!dir.exists(directory))
        dir.mkpath(directory);
    g_logPath = directory + "/gpsp4cute.log";
    QFile file(g_logPath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&file);
        out << "\n========== gpSP4Cute session "
            << QDateTime::currentDateTime().toString(Qt::ISODate)
            << " ==========\n";
        out.flush();
        file.close();
    }
    }
    qInstallMsgHandler(gpspQtMessageHandler);
    gpspLog("Automatic logging initialized");
}

void gpspLog(const QString &message)
{
    QMutexLocker lock(&g_logMutex);
    if (g_logPath.isEmpty())
        g_logPath = "E:/gpSP4Cute/logs/gpsp4cute.log";
    QDir().mkpath("E:/gpSP4Cute/logs");
    QFile file(g_logPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        return;
    QTextStream out(&file);
    out << QDateTime::currentDateTime().toString(Qt::ISODate)
        << " " << message << "\n";
    out.flush();
    file.close();
}
