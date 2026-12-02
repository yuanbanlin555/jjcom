#include "core/logger/Logger.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QMutexLocker>

namespace jjcom::core {

Logger &Logger::instance()
{
    static Logger s_instance;   // 函数内静态：只构造一次，程序退出自动析构，不需要手动 delete
    return s_instance;
}

Logger::Logger(QObject *parent)
    : QObject(parent)
{
    // 把 LogEntry 注册进 Qt 元类型系统。不注册的话，带 LogEntry 参数的信号
    // 在队列连接（跨线程）时会投递失败，只在控制台留一句 warning
    qRegisterMetaType<LogEntry>("jjcom::core::LogEntry");
}

void Logger::log(LogLevel level, const QString &category, const QString &message)
{
    LogEntry entry;
    entry.timestampMs = QDateTime::currentMSecsSinceEpoch();
    entry.level = level;
    entry.category = category;
    entry.message = message;

    // 用花括号限定 QMutexLocker 的作用域：锁只保护 m_buffer 这段，
    // 后面的写文件和发信号都不能在锁里做（发信号可能回调到别的线程，容易死锁）
    {
        QMutexLocker locker(&m_mutex);
        if (m_buffer.size() >= kMaxBufferSize)
            m_buffer.removeFirst();   // 环形缓冲：满了丢最旧的一条
        m_buffer.append(entry);
    }

    writeToFile(entry);     // 同步写盘，日志量大时会拖慢调用线程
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
    QMutexLocker locker(&m_mutex);   // 返回拷贝，不是引用 —— 调用方拿去用不会跟写入打架
    return m_buffer;
}

QString Logger::levelToString(LogLevel level)
{
    switch (level) {
    case LogLevel::Debug:   return QStringLiteral("DEBUG");
    case LogLevel::Info:    return QStringLiteral("INFO");
    case LogLevel::Warning: return QStringLiteral("WARN");   // 注意是 WARN 不是 WARNING，QML 过滤按这个匹配
    case LogLevel::Error:   return QStringLiteral("ERROR");
    }
    return QStringLiteral("?");   // 枚举越界时的兜底，避免返回空串
}

void Logger::writeToFile(const LogEntry &entry)
{
    // 目录只建一次：static 局部变量在首次执行到这儿时初始化
    static bool s_initDir = false;
    if (!s_initDir) {
        QDir().mkpath(QStringLiteral("logs"));
        s_initDir = true;
    }
    // 按天分文件：logs/app-YYYYMMDD.log
    const QString fileName = QStringLiteral("logs/app-%1.log")
                                 .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd")));
    QFile file(fileName);
    if (!file.open(QIODevice::Append | QIODevice::Text))   // Append：多进程/多次运行都续写
        return;                                            // 打不开就算了，日志失败不能影响主流程
    const QString line = QStringLiteral("[%1] [%2] [%3] %4\n")
                             .arg(QDateTime::fromMSecsSinceEpoch(entry.timestampMs)
                                      .toString(QStringLiteral("yyyy-MM-dd hh:mm:ss.zzz")))
                             .arg(levelToString(entry.level))
                             .arg(entry.category)
                             .arg(entry.message);
    file.write(line.toUtf8());   // 明确转 UTF-8，否则中文在 Windows 记事本里会乱码
    file.close();                // QFile 析构也会关，但这里显式关，避免每条日志占着句柄
}

} // namespace jjcom::core
