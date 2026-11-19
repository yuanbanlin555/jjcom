#include "modules/tcp_server/TcpServerViewModel.h"

#include "modules/tcp_server/TcpServerDriver.h"
#include "core/codec/DataCodec.h"
#include "core/config/ConfigService.h"
#include "services/GlobalTrafficService.h"

#include <utility>

namespace jjcom::modules::tcp_server {

namespace {
const QString kModuleKey = QStringLiteral("modules/tcp_server/");
}

TcpServerViewModel::TcpServerViewModel(jjcom::services::GlobalTrafficService *traffic,
                                       jjcom::core::ConfigService *config,
                                       QObject *parent)
    : QObject(parent)
    , m_driver(std::make_unique<TcpServerDriver>())
    , m_messages(std::make_unique<jjcom::models::MessageLogModel>())
    , m_traffic(traffic)
    , m_config(config)
{
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::dataReceived,
            this, &TcpServerViewModel::onDataReceived);
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::stateChanged,
            this, &TcpServerViewModel::onStateChanged);
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::bytesWritten,
            this, &TcpServerViewModel::onBytesWritten);
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::errorOccurred,
            this, &TcpServerViewModel::onErrorOccurred);
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::channelAdded,
            this, &TcpServerViewModel::onChannelAdded);
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::channelRemoved,
            this, &TcpServerViewModel::onChannelRemoved);

    // 恢复上一次使用的监听参数
    loadSettings();

    if (m_traffic)
        m_traffic->registerDriverKey(m_driverKey);
}

TcpServerViewModel::~TcpServerViewModel()
{
    if (m_driver)
        m_driver->close();
    if (m_traffic)
        m_traffic->unregisterDriverKey(m_driverKey);
}

void TcpServerViewModel::loadSettings()
{
    if (!m_config)
        return;
    m_loading = true;
    setListenAddress(m_config->value(kModuleKey + QStringLiteral("listenAddress"),
                                     m_listenAddress).toString());
    setPort(m_config->value(kModuleKey + QStringLiteral("port"), m_port).toInt());
    setHexDisplay(m_config->value(kModuleKey + QStringLiteral("hexDisplay"), false).toBool());
    setHexSend(m_config->value(kModuleKey + QStringLiteral("hexSend"), false).toBool());
    m_loading = false;
}

void TcpServerViewModel::saveSetting(const QString &key, const QVariant &value)
{
    if (!m_config || m_loading)
        return;
    m_config->setValue(kModuleKey + key, value);
}

void TcpServerViewModel::setListenAddress(const QString &address)
{
    if (m_listenAddress == address)
        return;
    m_listenAddress = address;
    saveSetting(QStringLiteral("listenAddress"), address);
    emit listenAddressChanged();
}

void TcpServerViewModel::setPort(int port)
{
    if (m_port == port || port <= 0)
        return;
    m_port = port;
    saveSetting(QStringLiteral("port"), port);
    emit portChanged();
}

void TcpServerViewModel::setTargetIndex(int index)
{
    if (m_targetIndex == index)
        return;
    m_targetIndex = index;
    emit targetIndexChanged();
}

void TcpServerViewModel::setHexDisplay(bool hex)
{
    if (m_hexDisplay == hex)
        return;
    m_hexDisplay = hex;
    m_messages->setHexMode(hex);
    saveSetting(QStringLiteral("hexDisplay"), hex);
    emit hexDisplayChanged();
}

void TcpServerViewModel::setHexSend(bool hex)
{
    if (m_hexSend == hex)
        return;
    m_hexSend = hex;
    saveSetting(QStringLiteral("hexSend"), hex);
    emit hexSendChanged();
}

bool TcpServerViewModel::startServer()
{
    if (m_listening)
        return true;

    jjcom::core::CommunicationConfig cfg;
    cfg.driverType = QStringLiteral("tcp_server");
    cfg.params.insert(QStringLiteral("listenAddress"), m_listenAddress);
    cfg.params.insert(QStringLiteral("port"), m_port);

    QString reason;
    if (!m_driver->validateConfiguration(cfg, &reason)) {
        setLastError(reason);
        return false;
    }
    if (!m_driver->setConfiguration(cfg)) {
        setLastError(QStringLiteral("监听中，无法修改参数"));
        return false;
    }

    m_lastError.clear();
    const bool ok = m_driver->open();
    if (ok) {
        // 监听成功后立即进入 Connected 状态，接受客户端接入
        m_listening = true;
        m_statusText = QStringLiteral("监听 %1:%2").arg(m_listenAddress).arg(m_port);
        emit listeningChanged();
        emit statusTextChanged();
        if (m_traffic)
            m_traffic->publishState(m_driverKey, jjcom::core::ConnectionState::Connected, m_statusText);
    } else if (m_lastError.isEmpty()) {
        setLastError(QStringLiteral("端口监听失败，可能已被占用"));
    }
    return ok;
}

void TcpServerViewModel::stopServer()
{
    m_driver->close();
    m_listening = false;
    m_clientIds.clear();
    m_clientNames.clear();
    m_targetIndex = 0;
    emit clientsChanged();
    emit targetIndexChanged();
    emit listeningChanged();
    setStatusText(QStringLiteral("未监听"));
}

bool TcpServerViewModel::sendText(const QString &text)
{
    if (!m_listening) {
        setLastError(QStringLiteral("服务未启动，无法发送"));
        return false;
    }
    if (m_clientIds.isEmpty() && m_targetIndex > 0) {
        setLastError(QStringLiteral("目标客户端已断开"));
        return false;
    }

    const QByteArray payload = jjcom::core::encodePayload(text, m_hexSend);
    if (payload.isEmpty()) {
        setLastError(m_hexSend ? QStringLiteral("HEX 格式无效，示例：AA BB 01")
                               : QStringLiteral("发送内容为空"));
        return false;
    }

    QList<qint64> targets;
    if (m_targetIndex <= 0) {
        targets = m_clientIds;  // 广播
    } else if (m_targetIndex - 1 < m_clientIds.size()) {
        targets.append(m_clientIds.at(m_targetIndex - 1));
    }

    if (targets.isEmpty()) {
        setLastError(QStringLiteral("暂无客户端连接"));
        return false;
    }

    bool anySent = false;
    for (qint64 channelId : std::as_const(targets)) {
        if (m_driver->sendData(channelId, payload) >= 0)
            anySent = true;
    }

    if (!anySent) {
        setLastError(QStringLiteral("发送失败，客户端可能已断开"));
        return false;
    }

    m_messages->appendEntry(false, payload);
    return true;
}

void TcpServerViewModel::clearMessages()
{
    m_messages->clear();

    // 清空记录时统计同步归零
    m_rxBytes = 0;
    m_rxCount = 0;
    m_txBytes = 0;
    m_txCount = 0;
    emit statsChanged();
}

void TcpServerViewModel::onDataReceived(qint64 channelId, const QByteArray &data, qint64 timestampMs)
{
    m_rxBytes += data.size();
    ++m_rxCount;
    // 记录该条数据来自哪个客户端（ip:port），便于区分多从机
    const int clientIndex = m_clientIds.indexOf(channelId);
    const QString source = clientIndex >= 0 ? m_clientNames.value(clientIndex) : QString();
    m_messages->appendEntry(true, data, source);
    if (m_traffic)
        m_traffic->publishBytes(m_driverKey, channelId, 0, data.size(), timestampMs);
    emit statsChanged();
}

void TcpServerViewModel::onStateChanged(jjcom::core::ConnectionState state, const QString &detail)
{
    const bool nowListening = (state == jjcom::core::ConnectionState::Connected
                               || state == jjcom::core::ConnectionState::Connecting);
    if (m_listening != nowListening) {
        m_listening = nowListening;
        emit listeningChanged();
    }

    if (state == jjcom::core::ConnectionState::Error)
        setStatusText(QStringLiteral("监听失败"));
    else if (state == jjcom::core::ConnectionState::Disconnected)
        setStatusText(QStringLiteral("未监听"));
    else if (!detail.isEmpty())
        setStatusText(detail);
}

void TcpServerViewModel::onBytesWritten(qint64 channelId, qint64 bytes)
{
    m_txBytes += bytes;
    ++m_txCount;
    if (m_traffic)
        m_traffic->publishBytesSent(m_driverKey, channelId, bytes);
    emit statsChanged();
}

void TcpServerViewModel::onErrorOccurred(const jjcom::core::CommunicationError &error)
{
    setLastError(error.detail.isEmpty() ? error.message : error.detail);
    if (m_traffic)
        m_traffic->publishError(m_driverKey, error);
}

void TcpServerViewModel::onChannelAdded(qint64 channelId, const QString &name)
{
    m_clientIds.append(channelId);
    m_clientNames.append(name);
    emit clientsChanged();
}

void TcpServerViewModel::onChannelRemoved(qint64 channelId)
{
    const int index = m_clientIds.indexOf(channelId);
    if (index < 0)
        return;
    m_clientIds.removeAt(index);
    m_clientNames.removeAt(index);
    if (m_targetIndex > m_clientIds.size())
        m_targetIndex = 0;
    emit clientsChanged();
    emit targetIndexChanged();
}

void TcpServerViewModel::setLastError(const QString &message)
{
    if (m_lastError == message)
        return;
    m_lastError = message;
    emit lastErrorChanged();
}

void TcpServerViewModel::setStatusText(const QString &text)
{
    if (m_statusText == text)
        return;
    m_statusText = text;
    emit statusTextChanged();
}

} // namespace jjcom::modules::tcp_server
