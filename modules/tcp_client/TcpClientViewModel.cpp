#include "modules/tcp_client/TcpClientViewModel.h"

#include "modules/tcp_client/TcpClientDriver.h"
#include "core/codec/DataCodec.h"
#include "core/config/ConfigService.h"
#include "services/GlobalTrafficService.h"

namespace jjcom::modules::tcp_client {

namespace {
const QString kModuleKey = QStringLiteral("modules/tcp_client/");
}

TcpClientViewModel::TcpClientViewModel(jjcom::services::GlobalTrafficService *traffic,
                                       jjcom::core::ConfigService *config,
                                       QObject *parent)
    : QObject(parent)
    , m_driver(std::make_unique<TcpClientDriver>())
    , m_messages(std::make_unique<jjcom::models::MessageLogModel>())
    , m_traffic(traffic)
    , m_config(config)
{
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::dataReceived,
            this, &TcpClientViewModel::onDataReceived);
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::stateChanged,
            this, &TcpClientViewModel::onStateChanged);
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::bytesWritten,
            this, &TcpClientViewModel::onBytesWritten);
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::errorOccurred,
            this, &TcpClientViewModel::onErrorOccurred);

    // 恢复上一次使用的地址与显示选项
    loadSettings();

    if (m_traffic)
        m_traffic->registerDriverKey(m_driverKey);
}

TcpClientViewModel::~TcpClientViewModel()
{
    if (m_driver)
        m_driver->close();
    if (m_traffic)
        m_traffic->unregisterDriverKey(m_driverKey);
}

void TcpClientViewModel::loadSettings()
{
    if (!m_config)
        return;
    m_loading = true;
    setHost(m_config->value(kModuleKey + QStringLiteral("host"), m_host).toString());
    setPort(m_config->value(kModuleKey + QStringLiteral("port"), m_port).toInt());
    setHexDisplay(m_config->value(kModuleKey + QStringLiteral("hexDisplay"), false).toBool());
    setHexSend(m_config->value(kModuleKey + QStringLiteral("hexSend"), false).toBool());
    m_loading = false;
}

void TcpClientViewModel::saveSetting(const QString &key, const QVariant &value)
{
    if (!m_config || m_loading)
        return;
    m_config->setValue(kModuleKey + key, value);
}

void TcpClientViewModel::setHost(const QString &host)
{
    if (m_host == host)
        return;
    m_host = host;
    saveSetting(QStringLiteral("host"), host);
    emit hostChanged();
}

void TcpClientViewModel::setPort(int port)
{
    if (m_port == port || port <= 0)
        return;
    m_port = port;
    saveSetting(QStringLiteral("port"), port);
    emit portChanged();
}

void TcpClientViewModel::setHexDisplay(bool hex)
{
    if (m_hexDisplay == hex)
        return;
    m_hexDisplay = hex;
    m_messages->setHexMode(hex);
    saveSetting(QStringLiteral("hexDisplay"), hex);
    emit hexDisplayChanged();
}

void TcpClientViewModel::setHexSend(bool hex)
{
    if (m_hexSend == hex)
        return;
    m_hexSend = hex;
    saveSetting(QStringLiteral("hexSend"), hex);
    emit hexSendChanged();
}

bool TcpClientViewModel::connectToServer()
{
    if (m_connected)
        return true;

    jjcom::core::CommunicationConfig cfg;
    cfg.driverType = QStringLiteral("tcp_client");
    cfg.params.insert(QStringLiteral("host"), m_host);
    cfg.params.insert(QStringLiteral("port"), m_port);

    QString reason;
    if (!m_driver->validateConfiguration(cfg, &reason)) {
        setLastError(reason);
        return false;
    }
    if (!m_driver->setConfiguration(cfg)) {
        setLastError(QStringLiteral("连接进行中，无法修改参数"));
        return false;
    }
    m_lastError.clear();
    if (!m_driver->open()) {
        if (m_lastError.isEmpty())
            setLastError(QStringLiteral("TCP 连接失败"));
        return false;
    }
    return true;
}

void TcpClientViewModel::disconnectFromServer()
{
    m_driver->close();
}

bool TcpClientViewModel::sendText(const QString &text)
{
    if (!m_connected) {
        setLastError(QStringLiteral("尚未连接服务器，无法发送"));
        return false;
    }

    const QByteArray payload = jjcom::core::encodePayload(text, m_hexSend);
    if (payload.isEmpty()) {
        setLastError(m_hexSend ? QStringLiteral("HEX 格式无效，示例：AA BB 01")
                               : QStringLiteral("发送内容为空"));
        return false;
    }

    if (m_driver->sendData(0, payload) < 0) {
        setLastError(QStringLiteral("发送失败，连接可能已断开"));
        return false;
    }

    m_messages->appendEntry(false, payload);
    return true;
}

void TcpClientViewModel::clearMessages()
{
    m_messages->clear();

    // 清空记录时统计同步归零
    m_rxBytes = 0;
    m_rxCount = 0;
    m_txBytes = 0;
    m_txCount = 0;
    emit statsChanged();
}

void TcpClientViewModel::onDataReceived(qint64 channelId, const QByteArray &data, qint64 timestampMs)
{
    m_rxBytes += data.size();
    ++m_rxCount;
    m_messages->appendEntry(true, data);
    if (m_traffic)
        m_traffic->publishBytes(m_driverKey, channelId, 0, data.size(), timestampMs);
    emit statsChanged();
}

void TcpClientViewModel::onStateChanged(jjcom::core::ConnectionState state, const QString &detail)
{
    const bool nowConnected = (state == jjcom::core::ConnectionState::Connected);
    if (m_connected != nowConnected) {
        m_connected = nowConnected;
        emit connectedChanged();
    }

    switch (state) {
    case jjcom::core::ConnectionState::Connecting:
        setStatusText(QStringLiteral("连接中"));
        break;
    case jjcom::core::ConnectionState::Connected:
        setStatusText(detail.isEmpty() ? QStringLiteral("已连接") : detail);
        break;
    case jjcom::core::ConnectionState::Error:
        setStatusText(QStringLiteral("连接失败"));
        break;
    case jjcom::core::ConnectionState::Disconnected:
        setStatusText(QStringLiteral("未连接"));
        break;
    default:
        if (!detail.isEmpty())
            setStatusText(detail);
        break;
    }

    if (m_traffic)
        m_traffic->publishState(m_driverKey, state, detail);
}

void TcpClientViewModel::onBytesWritten(qint64 channelId, qint64 bytes)
{
    m_txBytes += bytes;
    ++m_txCount;
    if (m_traffic)
        m_traffic->publishBytesSent(m_driverKey, channelId, bytes);
    emit statsChanged();
}

void TcpClientViewModel::onErrorOccurred(const jjcom::core::CommunicationError &error)
{
    setLastError(error.detail.isEmpty() ? error.message : error.detail);
    if (m_traffic)
        m_traffic->publishError(m_driverKey, error);
}

void TcpClientViewModel::setLastError(const QString &message)
{
    if (m_lastError == message)
        return;
    m_lastError = message;
    emit lastErrorChanged();
}

void TcpClientViewModel::setStatusText(const QString &text)
{
    if (m_statusText == text)
        return;
    m_statusText = text;
    emit statusTextChanged();
}

} // namespace jjcom::modules::tcp_client
