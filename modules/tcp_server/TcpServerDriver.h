#ifndef JJCOM_MODULES_TCP_SERVER_TCPSERVERDRIVER_H
#define JJCOM_MODULES_TCP_SERVER_TCPSERVERDRIVER_H

#include <QHash>
#include <QStringList>

#include "core/communication/CommunicationDriverBase.h"

class QTcpServer;
class QTcpSocket;

namespace jjcom::modules::tcp_server {

/// TCP 服务端驱动：监听端口，每个接入客户端映射为一个 channel
class TcpServerDriver : public jjcom::core::CommunicationDriverBase {
    Q_OBJECT
public:
    explicit TcpServerDriver(QObject *parent = nullptr);
    ~TcpServerDriver() override;

    QString driverType() const override { return QStringLiteral("tcp_server"); }

    bool validateConfiguration(const jjcom::core::CommunicationConfig &cfg, QString *reason) const override;
    bool setConfiguration(const jjcom::core::CommunicationConfig &cfg) override;
    jjcom::core::CommunicationConfig configuration() const override { return m_config; }

    QList<qint64> channels() const override;
    QString channelName(qint64 channelId) const override;

    QStringList supportedOptions() const override;
    bool setOption(const QString &key, const QVariant &value) override;
    QVariant option(const QString &key) const override;

protected:
    bool doOpen(QString *error) override;
    void doClose() override;
    qint64 doWrite(qint64 channelId, const QByteArray &payload) override;

private:
    void setupClient(QTcpSocket *socket);

    QTcpServer *m_server = nullptr;
    QHash<qint64, QTcpSocket *> m_clients;
    QHash<qint64, QString>      m_clientNames;
    qint64  m_nextId = 1;
    QString m_listenAddress = QStringLiteral("0.0.0.0");
    int     m_port = 8001;
};

} // namespace jjcom::modules::tcp_server

#endif
