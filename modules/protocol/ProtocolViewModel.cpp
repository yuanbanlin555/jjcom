#include "modules/protocol/ProtocolViewModel.h"

#include "core/codec/DataCodec.h"
#include "core/protocol/ProtocolRegistry.h"

#include <QStringList>

namespace jjcom::modules::protocol {

ProtocolViewModel::ProtocolViewModel(QObject *parent)
    : QObject(parent)
{
    m_protocolIds = jjcom::core::ProtocolRegistry::instance().parserIds();
    // 固定展示顺序，避免注册表哈希顺序变化导致下拉框跳动
    QStringList ordered;
    for (const QString &id : {QStringLiteral("text_line"), QStringLiteral("magic_length"),
                              QStringLiteral("fixed_length")}) {
        if (m_protocolIds.contains(id))
            ordered.append(id);
    }
    for (const QString &id : m_protocolIds) {
        if (!ordered.contains(id))
            ordered.append(id);
    }
    m_protocolIds = ordered;

    for (const QString &id : m_protocolIds)
        m_protocols.append(jjcom::core::ProtocolRegistry::instance().parserName(id));

    setSummary(QStringLiteral("等待解析"));
}

QString ProtocolViewModel::currentParserId() const
{
    return m_protocolIds.value(m_protocolIndex);
}

void ProtocolViewModel::setProtocolIndex(int index)
{
    if (index < 0 || index >= m_protocolIds.size() || index == m_protocolIndex)
        return;
    m_protocolIndex = index;
    m_parser.reset();
    emit protocolIndexChanged();
    clearFrames();
    setSummary(QStringLiteral("解析器：%1").arg(m_protocols.value(index)));
}

void ProtocolViewModel::setMagic(const QString &magic)
{
    if (m_magic == magic)
        return;
    m_magic = magic;
    emit magicChanged();
}

void ProtocolViewModel::setLengthBytes(int bytes)
{
    if (m_lengthBytes == bytes || bytes <= 0)
        return;
    m_lengthBytes = bytes;
    emit lengthBytesChanged();
}

void ProtocolViewModel::setLittleEndian(bool little)
{
    if (m_littleEndian == little)
        return;
    m_littleEndian = little;
    emit littleEndianChanged();
}

void ProtocolViewModel::setLengthIncludesHeader(bool includes)
{
    if (m_lengthIncludesHeader == includes)
        return;
    m_lengthIncludesHeader = includes;
    emit lengthIncludesHeaderChanged();
}

void ProtocolViewModel::setFrameLength(int length)
{
    if (m_frameLength == length || length <= 0)
        return;
    m_frameLength = length;
    emit frameLengthChanged();
}

void ProtocolViewModel::ensureParser()
{
    const QString id = currentParserId();
    if (!m_parser || m_parser->id() != id) {
        m_parser = jjcom::core::ProtocolRegistry::instance().create(id);
        if (!m_parser) {
            setLastError(QStringLiteral("未注册的解析器：%1").arg(id));
            return;
        }
    }
    m_parser->configure(QVariantMap{
        {QStringLiteral("magic"), m_magic},
        {QStringLiteral("lengthBytes"), m_lengthBytes},
        {QStringLiteral("littleEndian"), m_littleEndian},
        {QStringLiteral("lengthIncludesHeader"), m_lengthIncludesHeader},
        {QStringLiteral("frameLength"), m_frameLength},
    });
}

void ProtocolViewModel::parseInput(const QString &input, bool hexInput)
{
    m_lastError.clear();
    emit lastErrorChanged();

    const QByteArray payload = jjcom::core::encodePayload(input, hexInput);
    if (payload.isEmpty()) {
        setLastError(hexInput ? QStringLiteral("HEX 格式无效，示例：AA 55 02 00 41 42")
                              : QStringLiteral("输入内容为空"));
        return;
    }

    ensureParser();
    if (!m_parser)
        return;

    m_parser->reset();
    const auto parsed = m_parser->feed(payload);

    m_frames.clear();
    for (const jjcom::core::ProtocolMessage &msg : parsed) {
        QStringList fieldLines;
        for (auto it = msg.fields.constBegin(); it != msg.fields.constEnd(); ++it) {
            fieldLines.append(QStringLiteral("%1=%2")
                                  .arg(it.key(), it.value().toString()));
        }

        QVariantMap row;
        row.insert(QStringLiteral("offset"), static_cast<qlonglong>(msg.offset));
        row.insert(QStringLiteral("length"), msg.length);
        row.insert(QStringLiteral("hex"),
                   QString::fromLatin1(msg.payload.toHex(' ').toUpper()));
        row.insert(QStringLiteral("text"), QString::fromUtf8(msg.payload));
        row.insert(QStringLiteral("fields"), fieldLines.join(QStringLiteral("  ")));
        m_frames.append(row);
    }
    emit framesChanged();

    m_pendingBytes = m_parser->pendingBytes();
    emit pendingBytesChanged();

    if (m_frames.isEmpty()) {
        setSummary(QStringLiteral("输入 %1 字节，未得到完整报文（剩余 %2 字节待成帧）")
                       .arg(payload.size())
                       .arg(m_pendingBytes));
    } else {
        setSummary(QStringLiteral("输入 %1 字节，解析出 %2 帧，剩余 %3 字节待成帧")
                       .arg(payload.size())
                       .arg(m_frames.size())
                       .arg(m_pendingBytes));
    }
}

void ProtocolViewModel::clearFrames()
{
    const bool hadPending = m_pendingBytes != 0;
    m_pendingBytes = 0;
    if (hadPending)
        emit pendingBytesChanged();

    if (m_frames.isEmpty())
        return;
    m_frames.clear();
    emit framesChanged();
}

void ProtocolViewModel::setLastError(const QString &message)
{
    if (m_lastError == message)
        return;
    m_lastError = message;
    emit lastErrorChanged();
}

void ProtocolViewModel::setSummary(const QString &text)
{
    if (m_summary == text)
        return;
    m_summary = text;
    emit summaryChanged();
}

} // namespace jjcom::modules::protocol
