#include "core/protocol/BuiltinParsers.h"

#include "core/codec/DataCodec.h"

namespace jjcom::core {

static constexpr int kMaxBuffer = 1 << 20;  // 1MB，防止异常输入无限增长

// ============================ TextLineParser ============================

void TextLineParser::configure(const QVariantMap &params)
{
    Q_UNUSED(params);
    reset();
}

QList<ProtocolMessage> TextLineParser::feed(const QByteArray &data)
{
    QList<ProtocolMessage> out;
    m_buffer.append(data);

    int start = 0;
    for (int i = 0; i < m_buffer.size(); ++i) {
        if (m_buffer.at(i) != '\n')
            continue;

        int lineEnd = i;
        if (lineEnd > start && m_buffer.at(lineEnd - 1) == '\r')
            --lineEnd;

        ProtocolMessage msg;
        msg.offset = m_baseOffset + start;
        msg.length = i - start + 1;
        msg.payload = m_buffer.mid(start, lineEnd - start);
        msg.fields.insert(QStringLiteral("text"), QString::fromUtf8(msg.payload));
        out.append(msg);
        start = i + 1;
    }

    if (start > 0) {
        m_buffer.remove(0, start);
        m_baseOffset += start;
    }
    if (m_buffer.size() > kMaxBuffer)
        reset();
    return out;
}

void TextLineParser::reset()
{
    m_buffer.clear();
    m_baseOffset = 0;
}

// ============================ MagicLengthParser ============================

void MagicLengthParser::configure(const QVariantMap &params)
{
    const QByteArray magic = parseHexString(params.value(QStringLiteral("magic")).toString());
    if (!magic.isEmpty())
        m_magic = magic;

    const int bytes = params.value(QStringLiteral("lengthBytes"), 2).toInt();
    if (bytes == 1 || bytes == 2 || bytes == 4)
        m_lengthBytes = bytes;

    m_littleEndian = params.value(QStringLiteral("littleEndian"), true).toBool();
    m_lengthIncludesHeader =
        params.value(QStringLiteral("lengthIncludesHeader"), false).toBool();
    reset();
}

int MagicLengthParser::readLength(const QByteArray &frame, int pos) const
{
    int value = 0;
    if (m_littleEndian) {
        for (int i = m_lengthBytes - 1; i >= 0; --i)
            value = (value << 8) | static_cast<quint8>(frame.at(pos + i));
    } else {
        for (int i = 0; i < m_lengthBytes; ++i)
            value = (value << 8) | static_cast<quint8>(frame.at(pos + i));
    }
    return value;
}

QList<ProtocolMessage> MagicLengthParser::feed(const QByteArray &data)
{
    QList<ProtocolMessage> out;
    m_buffer.append(data);

    while (true) {
        const int magicPos = m_buffer.indexOf(m_magic);
        if (magicPos < 0) {
            // 保留末尾可能构成魔数前缀的字节，其余丢弃
            const int keep = qMin(m_buffer.size(), m_magic.size() - 1);
            if (m_buffer.size() > keep) {
                m_baseOffset += m_buffer.size() - keep;
                m_buffer = m_buffer.right(keep);
            }
            break;
        }
        if (magicPos > 0) {
            m_baseOffset += magicPos;
            m_buffer.remove(0, magicPos);
        }

        const int headerSize = m_magic.size() + m_lengthBytes;
        if (m_buffer.size() < headerSize)
            break;

        const int length = readLength(m_buffer, m_magic.size());
        const int total = m_lengthIncludesHeader ? length : headerSize + length;
        if (total <= 0 || total > kMaxBuffer) {
            // 长度非法：跳过当前魔数，继续向后寻找
            m_baseOffset += 1;
            m_buffer.remove(0, 1);
            continue;
        }
        if (m_buffer.size() < total)
            break;

        ProtocolMessage msg;
        msg.offset = m_baseOffset;
        msg.length = total;
        msg.payload = m_buffer.left(total);
        msg.fields.insert(QStringLiteral("magic"),
                          QString::fromLatin1(msg.payload.left(m_magic.size()).toHex(' ').toUpper()));
        msg.fields.insert(QStringLiteral("length"), msg.length);

        const int payloadStart = headerSize;
        if (total > payloadStart) {
            msg.fields.insert(QStringLiteral("payload"),
                              QString::fromLatin1(msg.payload.mid(payloadStart).toHex(' ').toUpper()));
        }

        out.append(msg);
        m_buffer.remove(0, total);
        m_baseOffset += total;
    }

    if (m_buffer.size() > kMaxBuffer)
        reset();
    return out;
}

void MagicLengthParser::reset()
{
    m_buffer.clear();
    m_baseOffset = 0;
}

// ============================ FixedLengthParser ============================

void FixedLengthParser::configure(const QVariantMap &params)
{
    const int length = params.value(QStringLiteral("frameLength"), 8).toInt();
    if (length > 0 && length <= 65536)
        m_frameLength = length;
    reset();
}

QList<ProtocolMessage> FixedLengthParser::feed(const QByteArray &data)
{
    QList<ProtocolMessage> out;
    m_buffer.append(data);

    while (m_buffer.size() >= m_frameLength) {
        ProtocolMessage msg;
        msg.offset = m_baseOffset;
        msg.length = m_frameLength;
        msg.payload = m_buffer.left(m_frameLength);
        msg.fields.insert(QStringLiteral("text"), QString::fromUtf8(msg.payload));
        out.append(msg);

        m_buffer.remove(0, m_frameLength);
        m_baseOffset += m_frameLength;
    }

    if (m_buffer.size() > kMaxBuffer)
        reset();
    return out;
}

void FixedLengthParser::reset()
{
    m_buffer.clear();
    m_baseOffset = 0;
}

} // namespace jjcom::core
