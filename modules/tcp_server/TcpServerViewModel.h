#ifndef JJCOM_MODULES_TCP_SERVER_TCPSERVERVIEWMODEL_H
#define JJCOM_MODULES_TCP_SERVER_TCPSERVERVIEWMODEL_H

#include <memory>

#include <QObject>
#include <QString>
#include <QStringList>
#include <QList>
#include <QVariant>

#include "core/interfaces/ICommunicationDriver.h"
#include "models/MessageLogModel.h"

namespace jjcom::services { class GlobalTrafficService; }
namespace jjcom::core { class ConfigService; }

namespace jjcom::modules::tcp_server {

class TcpServerDriver;

/// TCP 服务端 ViewModel：监听配置、客户端列表、收发记录与统计
class TcpServerViewModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString listenAddress READ listenAddress WRITE setListenAddress NOTIFY listenAddressChanged)
    Q_PROPERTY(int port READ port WRITE setPort NOTIFY portChanged)
    Q_PROPERTY(bool listening READ listening NOTIFY listeningChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(QStringList clients READ clients NOTIFY clientsChanged)
    Q_PROPERTY(int clientCount READ clientCount NOTIFY clientsChanged)
    Q_PROPERTY(int targetIndex READ targetIndex WRITE setTargetIndex NOTIFY targetIndexChanged)
    Q_PROPERTY(bool hexDisplay READ hexDisplay WRITE setHexDisplay NOTIFY hexDisplayChanged)
    Q_PROPERTY(bool hexSend READ hexSend WRITE setHexSend NOTIFY hexSendChanged)
    Q_PROPERTY(jjcom::models::MessageLogModel *messages READ messages CONSTANT)
    Q_PROPERTY(qint64 rxBytes READ rxBytes NOTIFY statsChanged)
    Q_PROPERTY(qint64 txBytes READ txBytes NOTIFY statsChanged)
    Q_PROPERTY(int rxCount READ rxCount NOTIFY statsChanged)
    Q_PROPERTY(int txCount READ txCount NOTIFY statsChanged)
public:
    explicit TcpServerViewModel(jjcom::services::GlobalTrafficService *traffic,
                                jjcom::core::ConfigService *config,
                                QObject *parent = nullptr);
    ~TcpServerViewModel() override;

    QString listenAddress() const { return m_listenAddress; }
    void setListenAddress(const QString &address);

    int port() const { return m_port; }
    void setPort(int port);

    bool listening() const { return m_listening; }
    QString statusText() const { return m_statusText; }
    QString lastError() const { return m_lastError; }

    QStringList clients() const { return m_clientNames; }
    int clientCount() const { return m_clientIds.size(); }

    int targetIndex() const { return m_targetIndex; }
    void setTargetIndex(int index);

    bool hexDisplay() const { return m_hexDisplay; }
    void setHexDisplay(bool hex);

    bool hexSend() const { return m_hexSend; }
    void setHexSend(bool hex);

    jjcom::models::MessageLogModel *messages() const { return m_messages.get(); }

    qint64 rxBytes() const { return m_rxBytes; }
    qint64 txBytes() const { return m_txBytes; }
    int rxCount() const { return m_rxCount; }
    int txCount() const { return m_txCount; }

    Q_INVOKABLE bool startServer();
    Q_INVOKABLE void stopServer();
    Q_INVOKABLE bool sendText(const QString &text);
    Q_INVOKABLE void clearMessages();

signals:
    void listenAddressChanged();
    void portChanged();
    void listeningChanged();
    void statusTextChanged();
    void lastErrorChanged();
    void clientsChanged();
    void targetIndexChanged();
    void hexDisplayChanged();
    void hexSendChanged();
    void statsChanged();

private slots:
    void onDataReceived(qint64 channelId, const QByteArray &data, qint64 timestampMs);
    void onStateChanged(jjcom::core::ConnectionState state, const QString &detail);
    void onBytesWritten(qint64 channelId, qint64 bytes);
    void onErrorOccurred(const jjcom::core::CommunicationError &error);
    void onChannelAdded(qint64 channelId, const QString &name);
    void onChannelRemoved(qint64 channelId);

private:
    void setLastError(const QString &message);
    void setStatusText(const QString &text);

    /// 读取上一次使用的参数
    void loadSettings();
    /// 写单个参数；批量加载期间不落盘
    void saveSetting(const QString &key, const QVariant &value);

    std::unique_ptr<TcpServerDriver> m_driver;
    std::unique_ptr<jjcom::models::MessageLogModel> m_messages;
    jjcom::services::GlobalTrafficService *m_traffic = nullptr;
    jjcom::core::ConfigService            *m_config = nullptr;
    bool m_loading = false;

    QString m_driverKey = QStringLiteral("tcp_server#0");
    QString m_listenAddress = QStringLiteral("0.0.0.0");
    int     m_port = 8001;

    bool    m_listening = false;
    QString m_statusText = QStringLiteral("未监听");
    QString m_lastError;

    QList<qint64> m_clientIds;
    QStringList   m_clientNames;
    int           m_targetIndex = 0;  // 0 = 全部客户端

    bool m_hexDisplay = false;
    bool m_hexSend = false;

    qint64 m_rxBytes = 0;
    qint64 m_txBytes = 0;
    int    m_rxCount = 0;
    int    m_txCount = 0;
};

} // namespace jjcom::modules::tcp_server

#endif
