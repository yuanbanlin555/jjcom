#include "modules/tcp_server/TcpServerDriver.h"

#include <QDateTime>
#include <QHostAddress>
#include <QTcpServer>
#include <QTcpSocket>

#include <utility>

namespace jjcom::modules::tcp_server {

TcpServerDriver::TcpServerDriver(QObject *parent)
    : jjcom::core::CommunicationDriverBase(parent)
    , m_server(new QTcpServer(this))
{
    connect(m_server, &QTcpServer::newConnection, this, [this] {
        while (m_server->hasPendingConnections())
            setupClient(m_server->nextPendingConnection());
    });
}

TcpServerDriver::~TcpServerDriver()
{
    doClose();
}

void TcpServerDriver::setupClient(QTcpSocket *socket)
{
    const qint64 id = m_nextId++;
    m_clients.insert(id, socket);
    m_clientNames.insert(id,
                         QStringLiteral("%1:%2")
                             .arg(socket->peerAddress().toString())
                             .arg(socket->peerPort()));

    connect(socket, &QTcpSocket::readyRead, this, [this, id, socket] {
        const QByteArray data = socket->readAll();
        if (!data.isEmpty())
            emitDataReceived(id, data, QDateTime::currentMSecsSinceEpoch());
    });

    connect(socket, &QTcpSocket::disconnected, this, [this, id, socket] {
        m_clients.remove(id);
        m_clientNames.remove(id);
        emit channelRemoved(id);
        socket->deleteLater();
    });

    emit channelAdded(id, m_clientNames.value(id));
}

bool TcpServerDriver::validateConfiguration(const jjcom::core::CommunicationConfig &cfg,
                                            QString *reason) const
{
    const int port = cfg.params.value(QStringLiteral("port")).toInt();
    if (port <= 0 || port > 65535) {
        if (reason) *reason = QStringLiteral("端口必须在 1~65535 之间");
        return false;
    }
    return true;
}

bool TcpServerDriver::setConfiguration(const jjcom::core::CommunicationConfig &cfg)
{
    if (m_state == jjcom::core::ConnectionState::Connected)
        return false;

    m_config = cfg;
    const QString address = cfg.params.value(QStringLiteral("listenAddress")).toString().trimmed();
    if (!address.isEmpty())
        m_listenAddress = address;
    m_port = cfg.params.value(QStringLiteral("port")).toInt();
    return true;
}

QList<qint64> TcpServerDriver::channels() const
{
    return m_clients.keys();
}

QString TcpServerDriver::channelName(qint64 channelId) const
{
    return m_clientNames.value(channelId, QStringLiteral("未知客户端"));
}

QStringList TcpServerDriver::supportedOptions() const
{
    return {};
}

bool TcpServerDriver::setOption(const QString &key, const QVariant &value)
{
    Q_UNUSED(key);
    Q_UNUSED(value);
    return false;
}

QVariant TcpServerDriver::option(const QString &key) const
{
    Q_UNUSED(key);
    return {};
}

bool TcpServerDriver::doOpen(QString *error)
{
    const QHostAddress address(m_listenAddress);
    if (!m_server->listen(address, static_cast<quint16>(m_port))) {
        if (error)
            *error = m_server->errorString();
        return false;
    }
    // 监听成功即视为已连接，允许接收客户端接入与发送数据
    setState(jjcom::core::ConnectionState::Connected,
             QStringLiteral("监听 %1:%2").arg(m_listenAddress).arg(m_port));
    return true;
}

void TcpServerDriver::doClose()
{
    for (QTcpSocket *socket : std::as_const(m_clients)) {
        socket->disconnect(this);
        socket->abort();
        socket->deleteLater();
    }
    m_clients.clear();
    m_clientNames.clear();
    m_server->close();
}

qint64 TcpServerDriver::doWrite(qint64 channelId, const QByteArray &payload)
{
    QTcpSocket *socket = m_clients.value(channelId, nullptr);
    if (!socket || socket->state() != QAbstractSocket::ConnectedState)
        return -1;
    return socket->write(payload);
}

} // namespace jjcom::modules::tcp_server
