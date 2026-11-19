#ifndef JJCOM_MODULES_UDP_UDPDRIVER_H
#define JJCOM_MODULES_UDP_UDPDRIVER_H

#include <QStringList>

#include "core/communication/CommunicationDriverBase.h"

class QUdpSocket;

namespace jjcom::modules::udp {

/// UDP 驱动：绑定本地端口收发数据报，发送目标由配置指定
class UdpDriver : public jjcom::core::CommunicationDriverBase {
    Q_OBJECT
public:
    explicit UdpDriver(QObject *parent = nullptr);
    ~UdpDriver() override;

    QString driverType() const override { return QStringLiteral("udp"); }

    bool validateConfiguration(const jjcom::core::CommunicationConfig &cfg, QString *reason) const override;
    bool setConfiguration(const jjcom::core::CommunicationConfig &cfg) override;
    jjcom::core::CommunicationConfig configuration() const override { return m_config; }

    QList<qint64> channels() const override { return QList<qint64>{0}; }
    QString channelName(qint64 channelId) const override;

    QStringList supportedOptions() const override;
    bool setOption(const QString &key, const QVariant &value) override;
    QVariant option(const QString &key) const override;

    int boundPort() const;

protected:
    bool doOpen(QString *error) override;
    void doClose() override;
    qint64 doWrite(qint64 channelId, const QByteArray &payload) override;

private:
    QUdpSocket *m_socket = nullptr;
    int         m_localPort = 8002;
    QString     m_targetHost = QStringLiteral("127.0.0.1");
    int         m_targetPort = 8003;
};

} // namespace jjcom::modules::udp

#endif
