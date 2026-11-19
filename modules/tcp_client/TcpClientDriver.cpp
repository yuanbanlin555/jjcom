#include "modules/tcp_client/TcpClientDriver.h"

#include <QDateTime>
#include <QTcpSocket>

namespace jjcom::modules::tcp_client {

TcpClientDriver::TcpClientDriver(QObject *parent)
    : jjcom::core::CommunicationDriverBase(parent)
    , m_socket(new QTcpSocket(this))
{
    connect(m_socket, &QTcpSocket::connected, this, [this] {
        setState(jjcom::core::ConnectionState::Connected,
                 QStringLiteral("%1:%2").arg(m_host).arg(m_port));
    });

    connect(m_socket, &QTcpSocket::disconnected, this, [this] {
        if (m_state != jjcom::core::ConnectionState::Disconnected)
            setState(jjcom::core::ConnectionState::Disconnected);
    });

    connect(m_socket, &QTcpSocket::readyRead, this, [this] {
        const QByteArray data = m_socket->readAll();
        if (!data.isEmpty())
            emitDataReceived(0, data, QDateTime::currentMSecsSinceEpoch());
    });

    connect(m_socket, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        if (m_state == jjcom::core::ConnectionState::Connecting
            || m_state == jjcom::core::ConnectionState::Connected) {
            reportError(0, QStringLiteral("TCP 连接异常"), m_socket->errorString());
            setState(jjcom::core::ConnectionState::Error);
        }
    });
}

TcpClientDriver::~TcpClientDriver()
{
    doClose();
}

bool TcpClientDriver::validateConfiguration(const jjcom::core::CommunicationConfig &cfg, QString *reason) const
{
    const QString host = cfg.params.value(QStringLiteral("host")).toString().trimmed();
    const int port = cfg.params.value(QStringLiteral("port")).toInt();

    if (host.isEmpty()) {
        if (reason) *reason = QStringLiteral("请输入服务器地址");
        return false;
    }
    if (port <= 0 || port > 65535) {
        if (reason) *reason = QStringLiteral("端口必须在 1~65535 之间");
        return false;
    }
    return true;
}

bool TcpClientDriver::setConfiguration(const jjcom::core::CommunicationConfig &cfg)
{
    if (m_state == jjcom::core::ConnectionState::Connected
        || m_state == jjcom::core::ConnectionState::Connecting) {
        return false;
    }
    m_config = cfg;
    m_host = cfg.params.value(QStringLiteral("host")).toString().trimmed();
    m_port = static_cast<quint16>(cfg.params.value(QStringLiteral("port")).toInt());
    return true;
}

QString TcpClientDriver::channelName(qint64 channelId) const
{
    Q_UNUSED(channelId);
    return QStringLiteral("TCP 连接");
}

QStringList TcpClientDriver::supportedOptions() const
{
    return {};
}

bool TcpClientDriver::setOption(const QString &key, const QVariant &value)
{
    Q_UNUSED(key);
    Q_UNUSED(value);
    return false;
}

QVariant TcpClientDriver::option(const QString &key) const
{
    Q_UNUSED(key);
    return {};
}

bool TcpClientDriver::doOpen(QString *error)
{
    Q_UNUSED(error);
    if (m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->abort();

    // 异步连接，不阻塞 GUI 线程；连接结果由 connected / errorOccurred 信号处理
    m_socket->connectToHost(m_host, m_port);
    return true;
}

void TcpClientDriver::doClose()
{
    m_socket->abort();
}

qint64 TcpClientDriver::doWrite(qint64 channelId, const QByteArray &payload)
{
    Q_UNUSED(channelId);
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        return -1;
    return m_socket->write(payload);
}

} // namespace jjcom::modules::tcp_client
