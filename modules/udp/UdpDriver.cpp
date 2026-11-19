#include "modules/udp/UdpDriver.h"

#include <QDateTime>
#include <QHostAddress>
#include <QUdpSocket>

namespace jjcom::modules::udp {

UdpDriver::UdpDriver(QObject *parent)
    : jjcom::core::CommunicationDriverBase(parent)
    , m_socket(new QUdpSocket(this))
{
    connect(m_socket, &QUdpSocket::readyRead, this, [this] {
        while (m_socket->hasPendingDatagrams()) {
            QByteArray buffer;
            buffer.resize(static_cast<int>(m_socket->pendingDatagramSize()));
            m_socket->readDatagram(buffer.data(), buffer.size());
            if (!buffer.isEmpty())
                emitDataReceived(0, buffer, QDateTime::currentMSecsSinceEpoch());
        }
    });
}

UdpDriver::~UdpDriver()
{
    doClose();
}

bool UdpDriver::validateConfiguration(const jjcom::core::CommunicationConfig &cfg, QString *reason) const
{
    const int localPort = cfg.params.value(QStringLiteral("localPort")).toInt();
    const int targetPort = cfg.params.value(QStringLiteral("targetPort")).toInt();
    if (localPort < 0 || localPort > 65535) {
        if (reason) *reason = QStringLiteral("本地端口必须在 0~65535 之间");
        return false;
    }
    if (targetPort <= 0 || targetPort > 65535) {
        if (reason) *reason = QStringLiteral("目标端口必须在 1~65535 之间");
        return false;
    }
    return true;
}

bool UdpDriver::setConfiguration(const jjcom::core::CommunicationConfig &cfg)
{
    if (m_state == jjcom::core::ConnectionState::Connected)
        return false;

    m_config = cfg;
    m_localPort = cfg.params.value(QStringLiteral("localPort")).toInt();
    const QString host = cfg.params.value(QStringLiteral("targetHost")).toString().trimmed();
    if (!host.isEmpty())
        m_targetHost = host;
    m_targetPort = cfg.params.value(QStringLiteral("targetPort")).toInt();
    return true;
}

QString UdpDriver::channelName(qint64 channelId) const
{
    Q_UNUSED(channelId);
    return QStringLiteral("UDP");
}

QStringList UdpDriver::supportedOptions() const
{
    return {};
}

bool UdpDriver::setOption(const QString &key, const QVariant &value)
{
    Q_UNUSED(key);
    Q_UNUSED(value);
    return false;
}

QVariant UdpDriver::option(const QString &key) const
{
    Q_UNUSED(key);
    return {};
}

int UdpDriver::boundPort() const
{
    return static_cast<int>(m_socket->localPort());
}

bool UdpDriver::doOpen(QString *error)
{
    if (!m_socket->bind(QHostAddress::AnyIPv4, static_cast<quint16>(m_localPort))) {
        if (error)
            *error = m_socket->errorString();
        return false;
    }
    setState(jjcom::core::ConnectionState::Connected,
             QStringLiteral("已绑定端口 %1").arg(m_socket->localPort()));
    return true;
}

void UdpDriver::doClose()
{
    m_socket->close();
}

qint64 UdpDriver::doWrite(qint64 channelId, const QByteArray &payload)
{
    Q_UNUSED(channelId);
    const QHostAddress target(m_targetHost);
    if (target.isNull())
        return -1;

    const qint64 sent = m_socket->writeDatagram(payload, target,
                                                static_cast<quint16>(m_targetPort));
    return sent;
}

} // namespace jjcom::modules::udp
