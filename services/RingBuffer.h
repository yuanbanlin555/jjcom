#ifndef JJCOM_SERVICES_RINGBUFFER_H
#define JJCOM_SERVICES_RINGBUFFER_H

#include <QObject>
#include <QByteArray>
#include <QHash>
#include <QList>

namespace jjcom::services {

/// 会话级环形字节缓冲：唯一信源，单 Writer 多 Reader。
/// 所有消费者（传输层分帧、协议解析、文件导出）从这里读取。
///
/// 设计要点：
///  1. 对外只用"绝对 offset"（从开机起累计的字节序号），不用裸指针/下标。
///     这样 Reader 之间互不干扰，也能跨线程定位。
///  2. 只有唯一的 Writer（会话的 Controller）能 append，所以写侧不需要锁；
///     读侧靠 Reader 加锁区间，告诉缓冲区"这几字节我还没读完，别覆盖"。
///  3. 满了不报错、只丢最旧的（除非被 Reader 锁住，那时 append 会拒绝并返回 -1）。
class RingBuffer : public QObject {
    Q_OBJECT
public:
    explicit RingBuffer(qint64 maxBytes = 64 * 1024 * 1024, QObject *parent = nullptr);
    ~RingBuffer() override;

    // ---- Writer API（会话内唯一 Writer：Controller） ----

    /// 写入 chunk，返回本次写入起点的绝对 offset（即写入前的 newestOffset）。
    /// 若全部区间被 Reader 锁定返回 -1。
    /// 返回值很重要：监控/日志要靠它算出"这条数据在整个流里的位置"。
    qint64 append(const QByteArray &chunk, qint64 timestampMs);
    qint64 append(const char *data, qint64 size, qint64 timestampMs);   // 零拷贝重载，驱动直接给裸指针时用

    void clear();   // 清空数据并把读写游标一起归零（会连带失效所有 Reader 的游标）

    // ---- 状态查询 ----
    qint64 oldestOffset() const { return m_oldestOffset; }   // 仍可读的最早字节序号
    qint64 newestOffset() const { return m_newestOffset; }   // 已写入的下一个位置
    qint64 available()   const { return m_newestOffset - m_oldestOffset; }   // 当前可读字节数
    qint64 capacity()    const { return m_maxBytes; }         // 总容量（默认 64MB）

    // ---- Reader ----
    class Reader;                                   // 前向声明：Reader 定义在下面
    Reader *createReader(qint64 startOffset = -1);  // -1 表示从"当前最新"开始，即只收新数据

signals:
    void appendRejected(qint64 requestedBytes);                     // 被锁住写不进，UI 可提示"缓冲已满"
    void dataDropped(qint64 droppedBytes, qint64 oldestOffsetAfter); // 溢出丢了多少字节

private:
    /// 把物理位置转换为数据索引
    /// （绝对 offset 是无限增长的，落到 QByteArray 里要取模，这就是"环形"的实现方式）
    qint64 physicalIndex(qint64 absOffset) const;

    /// 计算未锁定区间内可丢弃的字节数上限
    /// 丢弃前要确认哪些字节还有 Reader 锁着，否则会把别人正在读的数据覆盖掉
    qint64 maxDroppable() const;

    qint64 m_maxBytes;
    qint64 m_oldestOffset = 0;
    qint64 m_newestOffset = 0;
    QByteArray m_data;

    // 锁表：起点 absOffset -> 长度；并集后为不可丢弃区间
    QHash<qint64, qint64> m_locks;

    QList<Reader *> m_readers;   // 所有活着的 Reader，Buffer 析构时负责标记失效

public:
    class Reader {
    public:
        Reader(RingBuffer *buf, qint64 startOffset);
        ~Reader();
        // 禁止拷贝：Reader 析构时会向 Buffer 注销并释放锁，
        // 如果能拷贝，两份副本析构就会重复注销 / 锁计数错乱
        Reader(const Reader &) = delete;
        Reader &operator=(const Reader &) = delete;

        qint64 cursor() const { return m_cursor; }   // 我读到哪个绝对 offset 了
        bool   available() const;                    // 是否还有新数据可读

        qint64 read(char *dataOut, qint64 maxBytes); // 最多读 maxBytes，返回实际读到的字节数
        void   seek(qint64 absOffset);              // 跳到指定位置（偏移已被丢弃会被拒绝）
        void   skipToEnd();                         // 无视现有数据，直接跟到最新（用于"只看新数据"）

        void   lockRange(qint64 length);   // 锁住 [cursor, cursor+length)，期间 Buffer 不会覆盖
        void   unlockRange();              // 读完后必须调，否则缓冲会一直被占着不能丢
        bool   hasLock() const { return m_lockLen > 0; }

    private:
        RingBuffer *m_buf;       // 所属缓冲，不拥有
        qint64 m_cursor;         // 读游标（绝对 offset）
        qint64 m_lockLen = 0;    // 当前持有的锁长度（从 m_cursor 开始）
        qint64 m_lockStart = -1;
    };

    friend class Reader;   // 让 Reader 能访问 private 的锁表和数据
};

} // namespace jjcom::services

#endif
