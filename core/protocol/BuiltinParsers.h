#ifndef JJCOM_CORE_PROTOCOL_BUILTINPARSERS_H
#define JJCOM_CORE_PROTOCOL_BUILTINPARSERS_H

#include <QByteArray>
#include <QString>

#include "core/protocol/IProtocolParser.h"

namespace jjcom::core {

/// 按行切分：\n 或 \r\n 结尾；fields 提供 text。
class TextLineParser : public IProtocolParser {
public:
    QString id() const override { return QStringLiteral("text_line"); }
    QString displayName() const override { return QStringLiteral("文本行（\\n 结尾）"); }
    void configure(const QVariantMap &params) override;
    QList<ProtocolMessage> feed(const QByteArray &data) override;
    int pendingBytes() const override { return m_buffer.size(); }
    void reset() override;

private:
    QByteArray m_buffer;
    qint64     m_baseOffset = 0;
};

/// 魔数 + 长度字段：先定位魔数，再按长度字段取出整帧。
class MagicLengthParser : public IProtocolParser {
public:
    QString id() const override { return QStringLiteral("magic_length"); }
    QString displayName() const override { return QStringLiteral("魔数 + 长度"); }
    void configure(const QVariantMap &params) override;
    QList<ProtocolMessage> feed(const QByteArray &data) override;
    int pendingBytes() const override { return m_buffer.size(); }
    void reset() override;

private:
    int readLength(const QByteArray &frame, int pos) const;

    QByteArray m_magic = QByteArray::fromHex("AA55");
    int        m_lengthBytes = 2;
    bool       m_littleEndian = true;
    bool       m_lengthIncludesHeader = false;
    QByteArray m_buffer;
    qint64     m_baseOffset = 0;
};

/// 定长分帧：每 N 字节切一帧。
class FixedLengthParser : public IProtocolParser {
public:
    QString id() const override { return QStringLiteral("fixed_length"); }
    QString displayName() const override { return QStringLiteral("定长分帧"); }
    void configure(const QVariantMap &params) override;
    QList<ProtocolMessage> feed(const QByteArray &data) override;
    int pendingBytes() const override { return m_buffer.size(); }
    void reset() override;

private:
    int        m_frameLength = 8;
    QByteArray m_buffer;
    qint64     m_baseOffset = 0;
};

} // namespace jjcom::core

#endif
