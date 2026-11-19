#ifndef JJCOM_SERVICES_RINGBUFFER_H
#define JJCOM_SERVICES_RINGBUFFER_H

#include <QObject>
#include <QByteArray>
#include <QHash>
#include <QList>

namespace jjcom::services {

/// 会话级环形字节缓冲：唯一信源，单 Writer 多 Reader。
/// 所有消费者（传输层分帧、协议解析、文件导出）从这里读取。
class RingBuffer : public QObject {
    Q_OBJECT
public:
    explicit RingBuffer(qint64 maxBytes = 64 * 1024 * 1024, QObject *parent = nullptr);
    ~RingBuffer() override;

    // ---- Writer API（会话内唯一 Writer：Controller） ----

    /// 写入 chunk，返回本次写入起点的绝对 offset（即写入前的 newestOffset）。
    /// 若全部区间被 Reader 锁定返回 -1。
    qint64 append(const QByteArray &chunk, qint64 timestampMs);
    qint64 append(const char *data, qint64 size, qint64 timestampMs);

    void clear();

    // ---- 状态查询 ----
    qint64 oldestOffset() const { return m_oldestOffset; }
    qint64 newestOffset() const { return m_newestOffset; }
    qint64 available()   const { return m_newestOffset - m_oldestOffset; }
    qint64 capacity()    const { return m_maxBytes; }

    // ---- Reader ----
    class Reader;
    Reader *createReader(qint64 startOffset = -1);

signals:
    void appendRejected(qint64 requestedBytes);
    void dataDropped(qint64 droppedBytes, qint64 oldestOffsetAfter);

private:
    /// 把物理位置转换为数据索引
    qint64 physicalIndex(qint64 absOffset) const;

    /// 计算未锁定区间内可丢弃的字节数上限
    qint64 maxDroppable() const;

    qint64 m_maxBytes;
    qint64 m_oldestOffset = 0;
    qint64 m_newestOffset = 0;
    QByteArray m_data;

    // 锁表：起点 absOffset -> 长度；并集后为不可丢弃区间
    QHash<qint64, qint64> m_locks;

    QList<Reader *> m_readers;

public:
    class Reader {
    public:
        Reader(RingBuffer *buf, qint64 startOffset);
        ~Reader();
        Reader(const Reader &) = delete;
        Reader &operator=(const Reader &) = delete;

        qint64 cursor() const { return m_cursor; }
        bool   available() const;

        qint64 read(char *dataOut, qint64 maxBytes);
        void   seek(qint64 absOffset);
        void   skipToEnd();

        void   lockRange(qint64 length);
        void   unlockRange();
        bool   hasLock() const { return m_lockLen > 0; }

    private:
        RingBuffer *m_buf;
        qint64 m_cursor;
        qint64 m_lockLen = 0;   // 当前持有的锁长度（从 m_cursor 开始）
        qint64 m_lockStart = -1;
    };

    friend class Reader;
};

} // namespace jjcom::services

#endif
