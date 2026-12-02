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
    qint64      offset = 0;   // 从输入流第几个字节开始（粘包/半包时用来定位）
    int         length = 0;   // 报文总长（字节）
    QByteArray  payload;      // 原始字节，HEX 显示就靠它
    QVariantMap fields;       // 解析出的语义字段，界面"解析字段"列就是遍历它拼出来的
};

/// 协议解析器接口。实现者只负责"字节流 -> 报文列表"，不依赖 UI 与具体驱动。
/// 不带 QObject 宏，便于被 ProtocolRegistry 以工厂方式创建。
///
/// 核心是 feed() 的语义：可以喂半截数据，内部留着残余，下次接着拼。
/// 所以解析器必须是有状态的（成员变量存缓冲），不能写成纯函数。
class IProtocolParser {
public:
    virtual ~IProtocolParser() = default;

    virtual QString id() const = 0;            // "line" / "length_field" / "fixed_length"
    virtual QString displayName() const = 0;   // 下拉框显示名
    virtual void    configure(const QVariantMap &params) = 0;   // 改魔数/长度字节/大小端等

    /// 喂入新数据，返回本次能够完整解析出的报文；未完成的尾部保留在内部缓冲。
    /// 返回空列表是正常情况（数据还不够一帧），不表示出错。
    virtual QList<ProtocolMessage> feed(const QByteArray &data) = 0;

    /// 当前内部缓冲中尚未成帧的字节数（用于提示"还差多少字节"）。
    /// QML 里那个 "剩余 N B 待成帧" 的黄色提示就是这个值。
    virtual int pendingBytes() const = 0;

    /// 清空内部缓冲与偏移基准。切换协议或清空输入时必须调，否则会拿旧残包继续解析。
    virtual void reset() = 0;
};

} // namespace jjcom::core

#endif
