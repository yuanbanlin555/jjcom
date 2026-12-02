#ifndef JJCOM_CORE_PROTOCOL_BUILTINPARSERS_H
#define JJCOM_CORE_PROTOCOL_BUILTINPARSERS_H

#include <QByteArray>
#include <QString>

#include "core/protocol/IProtocolParser.h"

namespace jjcom::core {

// 三个内置解析器。共同模式：
//   m_buffer  —— 上次没凑够一帧的残余字节，feed() 进来先 append 再从头切
//   m_baseOffset —— 已经"交出去"的字节总数，用来算 offset（否则每次 reset 偏移都归零）
// 都是纯 C++ 类（不带 Q_OBJECT），生命周期由 ProtocolViewModel 持有。

/// 按行切分：\n 或 \r\n 结尾；fields 提供 text。
class TextLineParser : public IProtocolParser {
public:
    QString id() const override { return QStringLiteral("text_line"); }
    QString displayName() const override { return QStringLiteral("文本行（\\n 结尾）"); }
    // 注意 displayName 里的 \\n 是给对方看的字面反斜杠+n，不是真换行
    void configure(const QVariantMap &params) override;   // 这个解析器无参数，参数表会被忽略
    QList<ProtocolMessage> feed(const QByteArray &data) override;
    int pendingBytes() const override { return m_buffer.size(); }
    void reset() override;

private:
    QByteArray m_buffer;          // 还没等到换行的尾巴
    qint64     m_baseOffset = 0;  // 已交付字节计数
};

/// 魔数 + 长度字段：先定位魔数，再按长度字段取出整帧。
/// 这是最常用的一种：报文头固定两字节魔数，后面跟长度，长度后才是数据区。
class MagicLengthParser : public IProtocolParser {
public:
    QString id() const override { return QStringLiteral("magic_length"); }
    QString displayName() const override { return QStringLiteral("魔数 + 长度"); }
    void configure(const QVariantMap &params) override;   // 设置 magic / lengthBytes / littleEndian / lengthIncludesHeader
    QList<ProtocolMessage> feed(const QByteArray &data) override;
    int pendingBytes() const override { return m_buffer.size(); }
    void reset() override;

private:
    int readLength(const QByteArray &frame, int pos) const;   // 按字节数+大小端把长度字段读成 int

    QByteArray m_magic = QByteArray::fromHex("AA55");   // 默认魔数 AA 55
    int        m_lengthBytes = 2;                       // 长度字段占几个字节：1/2/4
    bool       m_littleEndian = true;                   // 小端更常见（STM32 也是小端）
    bool       m_lengthIncludesHeader = false;           // 设备的长度字段是否把帧头算进去（各家不同，所以要开关）
    QByteArray m_buffer;
    qint64     m_baseOffset = 0;
};

/// 定长分帧：每 N 字节切一帧。
class FixedLengthParser : public IProtocolParser {
public:
    QString id() const override { return QStringLiteral("fixed_length"); }
    QString displayName() const override { return QStringLiteral("定长分帧"); }
    void configure(const QVariantMap &params) override;   // 设置 frameLength
    QList<ProtocolMessage> feed(const QByteArray &data) override;
    int pendingBytes() const override { return m_buffer.size(); }
    void reset() override;

private:
    int        m_frameLength = 8;   // 默认 8 字节一帧
    QByteArray m_buffer;
    qint64     m_baseOffset = 0;
};

} // namespace jjcom::core

#endif
