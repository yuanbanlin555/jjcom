#ifndef JJCOM_MODULES_UDP_UDPVIEWMODEL_H
#define JJCOM_MODULES_UDP_UDPVIEWMODEL_H

#include <memory>

#include <QObject>
#include <QString>
#include <QVariant>

#include "core/interfaces/ICommunicationDriver.h"
#include "models/MessageLogModel.h"

namespace jjcom::services { class GlobalTrafficService; }
namespace jjcom::core { class ConfigService; }

namespace jjcom::modules::udp {

class UdpDriver;

/// UDP ViewModel：本地绑定、目标地址、收发记录与统计
class UdpViewModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(int localPort READ localPort WRITE setLocalPort NOTIFY localPortChanged)
    Q_PROPERTY(QString targetHost READ targetHost WRITE setTargetHost NOTIFY targetHostChanged)
    Q_PROPERTY(int targetPort READ targetPort WRITE setTargetPort NOTIFY targetPortChanged)
    Q_PROPERTY(bool bound READ bound NOTIFY boundChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(bool hexDisplay READ hexDisplay WRITE setHexDisplay NOTIFY hexDisplayChanged)
    Q_PROPERTY(bool hexSend READ hexSend WRITE setHexSend NOTIFY hexSendChanged)
    Q_PROPERTY(jjcom::models::MessageLogModel *messages READ messages CONSTANT)
    Q_PROPERTY(qint64 rxBytes READ rxBytes NOTIFY statsChanged)
    Q_PROPERTY(qint64 txBytes READ txBytes NOTIFY statsChanged)
    Q_PROPERTY(int rxCount READ rxCount NOTIFY statsChanged)
    Q_PROPERTY(int txCount READ txCount NOTIFY statsChanged)
public:
    explicit UdpViewModel(jjcom::services::GlobalTrafficService *traffic,
                          jjcom::core::ConfigService *config,
                          QObject *parent = nullptr);
    ~UdpViewModel() override;

    int localPort() const { return m_localPort; }
    void setLocalPort(int port);

    QString targetHost() const { return m_targetHost; }
    void setTargetHost(const QString &host);

    int targetPort() const { return m_targetPort; }
    void setTargetPort(int port);

    bool bound() const { return m_bound; }
    QString statusText() const { return m_statusText; }
    QString lastError() const { return m_lastError; }

    bool hexDisplay() const { return m_hexDisplay; }
    void setHexDisplay(bool hex);

    bool hexSend() const { return m_hexSend; }
    void setHexSend(bool hex);

    jjcom::models::MessageLogModel *messages() const { return m_messages.get(); }

    qint64 rxBytes() const { return m_rxBytes; }
    qint64 txBytes() const { return m_txBytes; }
    int rxCount() const { return m_rxCount; }
    int txCount() const { return m_txCount; }

    Q_INVOKABLE bool bindPort();
    Q_INVOKABLE void unbindPort();
    Q_INVOKABLE bool sendText(const QString &text);
    Q_INVOKABLE void clearMessages();

signals:
    void localPortChanged();
    void targetHostChanged();
    void targetPortChanged();
    void boundChanged();
    void statusTextChanged();
    void lastErrorChanged();
    void hexDisplayChanged();
    void hexSendChanged();
    void statsChanged();

private slots:
    void onDataReceived(qint64 channelId, const QByteArray &data, qint64 timestampMs);
    void onStateChanged(jjcom::core::ConnectionState state, const QString &detail);
    void onBytesWritten(qint64 channelId, qint64 bytes);
    void onErrorOccurred(const jjcom::core::CommunicationError &error);

private:
    void setLastError(const QString &message);
    void setStatusText(const QString &text);

    /// 读取上一次使用的参数
    void loadSettings();
    /// 写单个参数；批量加载期间不落盘
    void saveSetting(const QString &key, const QVariant &value);

    std::unique_ptr<UdpDriver> m_driver;
    std::unique_ptr<jjcom::models::MessageLogModel> m_messages;
    jjcom::services::GlobalTrafficService *m_traffic = nullptr;
    jjcom::core::ConfigService            *m_config = nullptr;
    bool m_loading = false;

    QString m_driverKey = QStringLiteral("udp#0");
    int     m_localPort = 8002;
    QString m_targetHost = QStringLiteral("127.0.0.1");
    int     m_targetPort = 8003;

    bool    m_bound = false;
    QString m_statusText = QStringLiteral("未绑定");
    QString m_lastError;

    bool m_hexDisplay = false;
    bool m_hexSend = false;

    qint64 m_rxBytes = 0;
    qint64 m_txBytes = 0;
    int    m_rxCount = 0;
    int    m_txCount = 0;
};

} // namespace jjcom::modules::udp

#endif
