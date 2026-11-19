#include "services/RingBuffer.h"

#include <algorithm>

namespace jjcom::services {

RingBuffer::RingBuffer(qint64 maxBytes, QObject *parent)
    : QObject(parent)
    , m_maxBytes(maxBytes)
{
    m_data.reserve(static_cast<int>(maxBytes));
}

RingBuffer::~RingBuffer()
{
    qDeleteAll(m_readers);
}

qint64 RingBuffer::physicalIndex(qint64 absOffset) const
{
    if (m_maxBytes <= 0)
        return 0;
    // 以 oldestOffset 为环形起点
    return (absOffset - m_oldestOffset) % m_maxBytes;
}

qint64 RingBuffer::maxDroppable() const
{
    // 没有任何锁时可丢全部数据
    if (m_locks.isEmpty())
        return available();

    // 找到最早锁起点；锁起点之前的区间可丢
    qint64 earliestLockStart = m_newestOffset;
    for (auto it = m_locks.constBegin(); it != m_locks.constEnd(); ++it) {
        const qint64 s = it.key();
        if (s < earliestLockStart)
            earliestLockStart = s;
    }
    return std::max<qint64>(0, earliestLockStart - m_oldestOffset);
}

qint64 RingBuffer::append(const char *data, qint64 size, qint64 timestampMs)
{
    Q_UNUSED(timestampMs);
    if (size <= 0)
        return m_newestOffset;

    const qint64 droppable = maxDroppable();
    if (size > droppable + (m_maxBytes - available())) {
        // 即使把所有可丢的数据都丢掉也装不下，且剩下的全被锁了
        emit appendRejected(size);
        return -1;
    }

    // 丢弃最老的未锁定字节以腾出空间
    const qint64 need = available() + size - m_maxBytes;
    if (need > 0) {
        m_oldestOffset += need;
        emit dataDropped(need, m_oldestOffset);
    }

    const qint64 startOffset = m_newestOffset;

    // 写入物理环形存储
    if (m_data.size() < m_maxBytes) {
        m_data.resize(static_cast<int>(m_maxBytes));
    }
    const qint64 head = (startOffset - m_oldestOffset + need) % m_maxBytes;
    qint64 firstChunk = std::min(size, m_maxBytes - head);
    memcpy(m_data.data() + head, data, static_cast<size_t>(firstChunk));
    if (firstChunk < size) {
        memcpy(m_data.data(), data + firstChunk, static_cast<size_t>(size - firstChunk));
    }

    m_newestOffset += size;
    return startOffset;
}

qint64 RingBuffer::append(const QByteArray &chunk, qint64 timestampMs)
{
    return append(chunk.constData(), chunk.size(), timestampMs);
}

void RingBuffer::clear()
{
    m_oldestOffset = m_newestOffset;
    m_locks.clear();
}

RingBuffer::Reader *RingBuffer::createReader(qint64 startOffset)
{
    const qint64 start = (startOffset < 0) ? m_oldestOffset : startOffset;
    auto *r = new Reader(this, start);
    m_readers.append(r);
    return r;
}

// ==================== Reader ====================

RingBuffer::Reader::Reader(RingBuffer *buf, qint64 startOffset)
    : m_buf(buf)
    , m_cursor(std::max(startOffset, buf->m_oldestOffset))
{
}

RingBuffer::Reader::~Reader()
{
    unlockRange();
}

bool RingBuffer::Reader::available() const
{
    return m_cursor < m_buf->m_newestOffset;
}

qint64 RingBuffer::Reader::read(char *dataOut, qint64 maxBytes)
{
    if (maxBytes <= 0 || m_cursor >= m_buf->m_newestOffset)
        return 0;

    // 如果 cursor 已落后到 oldestOffset 之前，前移到 oldestOffset
    if (m_cursor < m_buf->m_oldestOffset)
        m_cursor = m_buf->m_oldestOffset;

    const qint64 end = std::min(m_cursor + maxBytes, m_buf->m_newestOffset);
    qint64 offset = 0;
    for (qint64 p = m_cursor; p < end; ) {
        const qint64 phys = m_buf->physicalIndex(p);
        const qint64 chunk = std::min(end - p, m_buf->m_maxBytes - phys);
        memcpy(dataOut + offset, m_buf->m_data.constData() + phys, static_cast<size_t>(chunk));
        offset += chunk;
        p += chunk;
    }
    m_cursor = end;
    return offset;
}

void RingBuffer::Reader::seek(qint64 absOffset)
{
    m_cursor = std::max(absOffset, m_buf->m_oldestOffset);
}

void RingBuffer::Reader::skipToEnd()
{
    m_cursor = m_buf->m_newestOffset;
}

void RingBuffer::Reader::lockRange(qint64 length)
{
    unlockRange();
    if (length <= 0)
        return;
    m_lockStart = m_cursor;
    m_lockLen = length;
    m_buf->m_locks.insert(m_lockStart, length);
}

void RingBuffer::Reader::unlockRange()
{
    if (m_lockLen > 0 && m_lockStart >= 0) {
        m_buf->m_locks.remove(m_lockStart);
        m_lockLen = 0;
        m_lockStart = -1;
    }
}

} // namespace jjcom::services
