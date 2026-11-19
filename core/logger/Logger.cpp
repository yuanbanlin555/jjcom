#include "core/logger/Logger.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QMutexLocker>

namespace jjcom::core {

Logger &Logger::instance()
{
    static Logger s_instance;
    return s_instance;
}

Logger::Logger(QObject *parent)
    : QObject(parent)
{
    qRegisterMetaType<LogEntry>("jjcom::core::LogEntry");
}

void Logger::log(LogLevel level, const QString &category, const QString &message)
{
    LogEntry entry;
    entry.timestampMs = QDateTime::currentMSecsSinceEpoch();
    entry.level = level;
    entry.category = category;
    entry.message = message;

    {
        QMutexLocker locker(&m_mutex);
        if (m_buffer.size() >= kMaxBufferSize)
            m_buffer.removeFirst();
        m_buffer.append(entry);
    }

    writeToFile(entry);
    emit entryAdded(entry);
}

void Logger::debug(const QString &category, const QString &message)
{
    log(LogLevel::Debug, category, message);
}

void Logger::info(const QString &category, const QString &message)
{
    log(LogLevel::Info, category, message);
}

void Logger::warning(const QString &category, const QString &message)
{
    log(LogLevel::Warning, category, message);
}

void Logger::error(const QString &category, const QString &message)
{
    log(LogLevel::Error, category, message);
}

QVector<LogEntry> Logger::recentEntries() const
{
    QMutexLocker locker(&m_mutex);
    return m_buffer;
}

QString Logger::levelToString(LogLevel level)
{
    switch (level) {
    case LogLevel::Debug:   return QStringLiteral("DEBUG");
    case LogLevel::Info:    return QStringLiteral("INFO");
    case LogLevel::Warning: return QStringLiteral("WARN");
    case LogLevel::Error:   return QStringLiteral("ERROR");
    }
    return QStringLiteral("?");
}

void Logger::writeToFile(const LogEntry &entry)
{
    static bool s_initDir = false;
    if (!s_initDir) {
        QDir().mkpath(QStringLiteral("logs"));
        s_initDir = true;
    }
    const QString fileName = QStringLiteral("logs/app-%1.log")
                                 .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd")));
    QFile file(fileName);
    if (!file.open(QIODevice::Append | QIODevice::Text))
        return;
    const QString line = QStringLiteral("[%1] [%2] [%3] %4\n")
                             .arg(QDateTime::fromMSecsSinceEpoch(entry.timestampMs)
                                      .toString(QStringLiteral("yyyy-MM-dd hh:mm:ss.zzz")))
                             .arg(levelToString(entry.level))
                             .arg(entry.category)
                             .arg(entry.message);
    file.write(line.toUtf8());
    file.close();
}

} // namespace jjcom::core
