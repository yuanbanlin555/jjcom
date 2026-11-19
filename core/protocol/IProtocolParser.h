#ifndef JJCOM_CORE_PROTOCOL_IPROTOCOLPARSER_H
#define JJCOM_CORE_PROTOCOL_IPROTOCOLPARSER_H

#include <QByteArray>
#include <QList>
#include <QString>
#include <QVariantMap>

namespace jjcom::core {

/// 一条解析出的报文。offset 为报文在输入流中的起始偏移，payload 为原始字节，
/// fields 为解析器补充的字段（如文本、长度、魔数等），供 UI 展示。
struct ProtocolMessage {
    qint64      offset = 0;
    int         length = 0;
    QByteArray  payload;
    QVariantMap fields;
};

/// 协议解析器接口。实现者只负责"字节流 -> 报文列表"，不依赖 UI 与具体驱动。
/// 不带 QObject 宏，便于被 ProtocolRegistry 以工厂方式创建。
class IProtocolParser {
public:
    virtual ~IProtocolParser() = default;

    virtual QString id() const = 0;
    virtual QString displayName() const = 0;
    virtual void    configure(const QVariantMap &params) = 0;

    /// 喂入新数据，返回本次能够完整解析出的报文；未完成的尾部保留在内部缓冲。
    virtual QList<ProtocolMessage> feed(const QByteArray &data) = 0;

    /// 当前内部缓冲中尚未成帧的字节数（用于提示"还差多少字节"）。
    virtual int pendingBytes() const = 0;

    /// 清空内部缓冲与偏移基准。
    virtual void reset() = 0;
};

} // namespace jjcom::core

#endif
