#ifndef JJCOM_CORE_LOGGER_H
#define JJCOM_CORE_LOGGER_H

#include <QObject>
#include <QString>
#include <QVector>
#include <QMutex>

namespace jjcom::core {

enum class LogLevel {
    Debug,      // 0
    Info,       // 1
    Warning,    // 2
    Error       // 3
};
// 注意：这个顺序被 QML 侧的下拉框直接当整数值用（LogPage 里 levelValues = [-1,0,1,2,3]），
// 调整枚举顺序会同步改动过滤逻辑，不是纯内部改动

struct LogEntry {
    qint64 timestampMs;   // 毫秒时间戳，格式化留给显示层，避免存字符串
    LogLevel level;       // 用枚举而不是字符串，过滤时比较整数快
    QString category;     // 分类，如 "app" / "serial" / "session"
    QString message;
};

/// 全局日志器：内存环形缓冲 + 按天落盘 + 信号通知界面。
/// 单例通过 instance() 拿，不 new、不 delete（函数内静态，进程退出自动析构）。
class Logger : public QObject {
    Q_OBJECT
public:
    static Logger &instance();   // Meyers 单例：首次调用时构造，C++11 保证初始化线程安全

    void log(LogLevel level, const QString &category, const QString &message);
    void debug(const QString &category, const QString &message);
    void info(const QString &category, const QString &message);
    void warning(const QString &category, const QString &message);
    void error(const QString &category, const QString &message);

    /// 获取内存环形日志（供 LogModel 使用）
    QVector<LogEntry> recentEntries() const;

    static QString levelToString(LogLevel level);

signals:
    void entryAdded(const jjcom::core::LogEntry &entry);   // 每写一条就发，LogModel 靠它增量刷新

private:
    explicit Logger(QObject *parent = nullptr);   // 私有：外部只能通过 instance() 拿
    void writeToFile(const LogEntry &entry);      // 每条都追加写文件（简单实现，不做异步队列）

    QVector<LogEntry> m_buffer;
    static constexpr int kMaxBufferSize = 5000;   // 内存里最多留 5000 条，超了丢最老的
    mutable QMutex m_mutex;                       // mutable：const 成员函数里也要加锁
};

} // namespace jjcom::core

Q_DECLARE_METATYPE(jjcom::core::LogEntry)
// 必须在命名空间外声明，否则跨信号/跨线程传 LogEntry 时会报 "未注册的类型"

#endif
