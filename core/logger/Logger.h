#ifndef JJCOM_CORE_LOGGER_H
#define JJCOM_CORE_LOGGER_H

#include <QObject>
#include <QString>
#include <QVector>
#include <QMutex>

namespace jjcom::core {

enum class LogLevel {
    Debug,
    Info,
    Warning,
    Error
};

struct LogEntry {
    qint64 timestampMs;
    LogLevel level;
    QString category;
    QString message;
};

class Logger : public QObject {
    Q_OBJECT
public:
    static Logger &instance();

    void log(LogLevel level, const QString &category, const QString &message);
    void debug(const QString &category, const QString &message);
    void info(const QString &category, const QString &message);
    void warning(const QString &category, const QString &message);
    void error(const QString &category, const QString &message);

    /// 获取内存环形日志（供 LogModel 使用）
    QVector<LogEntry> recentEntries() const;

    static QString levelToString(LogLevel level);

signals:
    void entryAdded(const jjcom::core::LogEntry &entry);

private:
    explicit Logger(QObject *parent = nullptr);
    void writeToFile(const LogEntry &entry);

    QVector<LogEntry> m_buffer;
    static constexpr int kMaxBufferSize = 5000;
    mutable QMutex m_mutex;
};

} // namespace jjcom::core

Q_DECLARE_METATYPE(jjcom::core::LogEntry)

#endif
