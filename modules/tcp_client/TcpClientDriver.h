#ifndef JJCOM_MODULES_TCP_CLIENT_TCPCLIENTDRIVER_H
#define JJCOM_MODULES_TCP_CLIENT_TCPCLIENTDRIVER_H

#include <QStringList>

#include "core/communication/CommunicationDriverBase.h"

class QTcpSocket;

namespace jjcom::modules::tcp_client {

/// TCP 客户端驱动（QTcpSocket，异步事件驱动，运行在 GUI 线程）
class TcpClientDriver : public jjcom::core::CommunicationDriverBase {
    Q_OBJECT
public:
    explicit TcpClientDriver(QObject *parent = nullptr);
    ~TcpClientDriver() override;

    QString driverType() const override { return QStringLiteral("tcp_client"); }

    bool validateConfiguration(const jjcom::core::CommunicationConfig &cfg, QString *reason) const override;
    bool setConfiguration(const jjcom::core::CommunicationConfig &cfg) override;
    jjcom::core::CommunicationConfig configuration() const override { return m_config; }

    QList<qint64> channels() const override { return QList<qint64>{0}; }
    QString channelName(qint64 channelId) const override;

    QStringList supportedOptions() const override;
    bool setOption(const QString &key, const QVariant &value) override;
    QVariant option(const QString &key) const override;

protected:
    bool doOpen(QString *error) override;
    void doClose() override;
    qint64 doWrite(qint64 channelId, const QByteArray &payload) override;

private:
    QTcpSocket *m_socket = nullptr;
    QString     m_host;
    quint16     m_port = 0;
};

} // namespace jjcom::modules::tcp_client

#endif
