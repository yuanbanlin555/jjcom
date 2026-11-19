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
class ProtocolViewModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList protocols READ protocols NOTIFY protocolsChanged)
    Q_PROPERTY(int protocolIndex READ protocolIndex WRITE setProtocolIndex NOTIFY protocolIndexChanged)
    Q_PROPERTY(QString magic READ magic WRITE setMagic NOTIFY magicChanged)
    Q_PROPERTY(int lengthBytes READ lengthBytes WRITE setLengthBytes NOTIFY lengthBytesChanged)
    Q_PROPERTY(bool littleEndian READ littleEndian WRITE setLittleEndian NOTIFY littleEndianChanged)
    Q_PROPERTY(bool lengthIncludesHeader READ lengthIncludesHeader WRITE setLengthIncludesHeader NOTIFY lengthIncludesHeaderChanged)
    Q_PROPERTY(int frameLength READ frameLength WRITE setFrameLength NOTIFY frameLengthChanged)
    Q_PROPERTY(QVariantList frames READ frames NOTIFY framesChanged)
    Q_PROPERTY(int pendingBytes READ pendingBytes NOTIFY pendingBytesChanged)
    Q_PROPERTY(QString summary READ summary NOTIFY summaryChanged)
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
    QString currentParserId() const;
    void    ensureParser();
    void    setLastError(const QString &message);
    void    setSummary(const QString &text);

    QStringList m_protocolIds;
    QStringList m_protocols;
    int         m_protocolIndex = 1;  // 默认"魔数 + 长度"

    QString m_magic = QStringLiteral("AA 55");
    int     m_lengthBytes = 2;
    bool    m_littleEndian = true;
    bool    m_lengthIncludesHeader = false;
    int     m_frameLength = 8;

    std::unique_ptr<jjcom::core::IProtocolParser> m_parser;
    QVariantList m_frames;
    int          m_pendingBytes = 0;
    QString      m_summary;
    QString      m_lastError;
};

} // namespace jjcom::modules::protocol

#endif
