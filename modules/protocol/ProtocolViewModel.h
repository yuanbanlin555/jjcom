#ifndef JJCOM_MODULES_PROTOCOL_PROTOCOLVIEWMODEL_H
#define JJCOM_MODULES_PROTOCOL_PROTOCOLVIEWMODEL_H

#include <memory>

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include "core/protocol/IProtocolParser.h"

namespace jjcom::modules::protocol {

/// 协议解析页 ViewModel：选择解析器、配置参数、输入原始数据并展示解析结果。
/// 只依赖 IProtocolParser / ProtocolRegistry 抽象，不包含任何具体解析器实现。
///
/// 设计上有个要点：配置项（魔数/长度字节/大小端/帧长）都先存成"原始参数"，
/// 每次变化再 ensureParser() 重新配一遍 —— 而不是直接写到解析器里。
/// 这样切换协议类型时，参数不会丢，切回来还是原来的配置。
class ProtocolViewModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList protocols READ protocols NOTIFY protocolsChanged)   // 下拉框显示名列表
    Q_PROPERTY(int protocolIndex READ protocolIndex WRITE setProtocolIndex NOTIFY protocolIndexChanged)
    // protocolIndex 直接对应协议类型：0=文本行 1=魔数+长度 2=定长（QML 里靠它决定显示哪组参数）
    Q_PROPERTY(QString magic READ magic WRITE setMagic NOTIFY magicChanged)    // "AA 55" 文本形式
    Q_PROPERTY(int lengthBytes READ lengthBytes WRITE setLengthBytes NOTIFY lengthBytesChanged)
    Q_PROPERTY(bool littleEndian READ littleEndian WRITE setLittleEndian NOTIFY littleEndianChanged)
    Q_PROPERTY(bool lengthIncludesHeader READ lengthIncludesHeader WRITE setLengthIncludesHeader NOTIFY lengthIncludesHeaderChanged)
    Q_PROPERTY(int frameLength READ frameLength WRITE setFrameLength NOTIFY frameLengthChanged)
    Q_PROPERTY(QVariantList frames READ frames NOTIFY framesChanged)   // [{offset,length,hex,fields}, ...]
    Q_PROPERTY(int pendingBytes READ pendingBytes NOTIFY pendingBytesChanged)   // 还没凑成帧的残余字节数
    Q_PROPERTY(QString summary READ summary NOTIFY summaryChanged)             // 一行摘要，如 "共 12 帧 / 0 剩余"
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
public:
    explicit ProtocolViewModel(QObject *parent = nullptr);

    QStringList protocols() const { return m_protocols; }
    int protocolIndex() const { return m_protocolIndex; }
    void setProtocolIndex(int index);

    QString magic() const { return m_magic; }
    void setMagic(const QString &magic);

    int lengthBytes() const { return m_lengthBytes; }
    void setLengthBytes(int bytes);

    bool littleEndian() const { return m_littleEndian; }
    void setLittleEndian(bool little);

    bool lengthIncludesHeader() const { return m_lengthIncludesHeader; }
    void setLengthIncludesHeader(bool includes);

    int frameLength() const { return m_frameLength; }
    void setFrameLength(int length);

    QVariantList frames() const { return m_frames; }
    int pendingBytes() const { return m_pendingBytes; }
    QString summary() const { return m_summary; }
    QString lastError() const { return m_lastError; }

    Q_INVOKABLE void parseInput(const QString &input, bool hexInput);
    // 每次解析都从 reset() 开始 —— 这是离线工具，输入框内容变了就整体重算，不做增量喂入
    Q_INVOKABLE void clearFrames();

signals:
    void protocolsChanged();
    void protocolIndexChanged();
    void magicChanged();
    void lengthBytesChanged();
    void littleEndianChanged();
    void lengthIncludesHeaderChanged();
    void frameLengthChanged();
    void framesChanged();
    void pendingBytesChanged();
    void summaryChanged();
    void lastErrorChanged();

private:
    QString currentParserId() const;   // 由 protocolIndex 查到解析器 id（"text_line"/"magic_length"/"fixed_length"）
    void    ensureParser();           // id 变了就重建解析器；没变就只 configure 一遍
    void    setLastError(const QString &message);
    void    setSummary(const QString &text);

    QStringList m_protocolIds;    // 内部 id，与下面的显示名同下标
    QStringList m_protocols;      // 给下拉框的名字
    int         m_protocolIndex = 1;  // 默认"魔数 + 长度"

    // 这一组是"待下发的参数"，不是解析器内部状态。
    // 每次改动都会 configure 到解析器，但值本身留在这里，所以切协议再切回来配置还在。
    QString m_magic = QStringLiteral("AA 55");
    int     m_lengthBytes = 2;
    bool    m_littleEndian = true;
    bool    m_lengthIncludesHeader = false;
    int     m_frameLength = 8;

    std::unique_ptr<jjcom::core::IProtocolParser> m_parser;   // 当前生效的解析器，切换时整个替换
    QVariantList m_frames;                                    // 给 QML 的结果快照（每次解析整体重建）
    int          m_pendingBytes = 0;
    QString      m_summary;
    QString      m_lastError;
};

} // namespace jjcom::modules::protocol

#endif
