#include "modules/udp/UdpViewModel.h"

#include "modules/udp/UdpDriver.h"
#include "core/codec/DataCodec.h"
#include "core/config/ConfigService.h"
#include "services/GlobalTrafficService.h"

namespace jjcom::modules::udp {

namespace {
const QString kModuleKey = QStringLiteral("modules/udp/");
}

UdpViewModel::UdpViewModel(jjcom::services::GlobalTrafficService *traffic,
                           jjcom::core::ConfigService *config,
                           QObject *parent)
    : QObject(parent)
    , m_driver(std::make_unique<UdpDriver>())
    , m_messages(std::make_unique<jjcom::models::MessageLogModel>())
    , m_traffic(traffic)
    , m_config(config)
{
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::dataReceived,
            this, &UdpViewModel::onDataReceived);
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::stateChanged,
            this, &UdpViewModel::onStateChanged);
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::bytesWritten,
            this, &UdpViewModel::onBytesWritten);
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::errorOccurred,
            this, &UdpViewModel::onErrorOccurred);

    // 恢复上一次使用的端口与目标地址
    loadSettings();

    if (m_traffic)
        m_traffic->registerDriverKey(m_driverKey);
}

UdpViewModel::~UdpViewModel()
{
    if (m_driver)
        m_driver->close();
    if (m_traffic)
        m_traffic->unregisterDriverKey(m_driverKey);
}

void UdpViewModel::loadSettings()
{
    if (!m_config)
        return;
    m_loading = true;
    setLocalPort(m_config->value(kModuleKey + QStringLiteral("localPort"), m_localPort).toInt());
    setTargetHost(m_config->value(kModuleKey + QStringLiteral("targetHost"),
                                  m_targetHost).toString());
    setTargetPort(m_config->value(kModuleKey + QStringLiteral("targetPort"),
                                  m_targetPort).toInt());
    setHexDisplay(m_config->value(kModuleKey + QStringLiteral("hexDisplay"), false).toBool());
    setHexSend(m_config->value(kModuleKey + QStringLiteral("hexSend"), false).toBool());
    m_loading = false;
}

void UdpViewModel::saveSetting(const QString &key, const QVariant &value)
{
    if (!m_config || m_loading)
        return;
    m_config->setValue(kModuleKey + key, value);
}

void UdpViewModel::setLocalPort(int port)
{
    if (m_localPort == port || port < 0)
        return;
    m_localPort = port;
    saveSetting(QStringLiteral("localPort"), port);
    emit localPortChanged();
}

void UdpViewModel::setTargetHost(const QString &host)
{
    if (m_targetHost == host)
        return;
    m_targetHost = host;
    saveSetting(QStringLiteral("targetHost"), host);
    emit targetHostChanged();
}

void UdpViewModel::setTargetPort(int port)
{
    if (m_targetPort == port || port <= 0)
        return;
    m_targetPort = port;
    saveSetting(QStringLiteral("targetPort"), port);
    emit targetPortChanged();
}

void UdpViewModel::setHexDisplay(bool hex)
{
    if (m_hexDisplay == hex)
        return;
    m_hexDisplay = hex;
    m_messages->setHexMode(hex);
    saveSetting(QStringLiteral("hexDisplay"), hex);
    emit hexDisplayChanged();
}

void UdpViewModel::setHexSend(bool hex)
{
    if (m_hexSend == hex)
        return;
    m_hexSend = hex;
    saveSetting(QStringLiteral("hexSend"), hex);
    emit hexSendChanged();
}

bool UdpViewModel::bindPort()
{
    if (m_bound)
        return true;

    jjcom::core::CommunicationConfig cfg;
    cfg.driverType = QStringLiteral("udp");
    cfg.params.insert(QStringLiteral("localPort"), m_localPort);
    cfg.params.insert(QStringLiteral("targetHost"), m_targetHost);
    cfg.params.insert(QStringLiteral("targetPort"), m_targetPort);

    QString reason;
    if (!m_driver->validateConfiguration(cfg, &reason)) {
        setLastError(reason);
        return false;
    }
    if (!m_driver->setConfiguration(cfg)) {
        setLastError(QStringLiteral("已绑定，无法修改参数"));
        return false;
    }

    m_lastError.clear();
    if (!m_driver->open()) {
        if (m_lastError.isEmpty())
            setLastError(QStringLiteral("UDP 端口绑定失败"));
        return false;
    }

    m_bound = true;
    emit boundChanged();
    return true;
}

void UdpViewModel::unbindPort()
{
    m_driver->close();
    m_bound = false;
    emit boundChanged();
    setStatusText(QStringLiteral("未绑定"));
}

bool UdpViewModel::sendText(const QString &text)
{
    if (!m_bound) {
        setLastError(QStringLiteral("尚未绑定端口，无法发送"));
        return false;
    }

    const QByteArray payload = jjcom::core::encodePayload(text, m_hexSend);
    if (payload.isEmpty()) {
        setLastError(m_hexSend ? QStringLiteral("HEX 格式无效，示例：AA BB 01")
                               : QStringLiteral("发送内容为空"));
        return false;
    }

    if (m_driver->sendData(0, payload) < 0) {
        setLastError(QStringLiteral("发送失败，请检查目标地址与端口"));
        return false;
    }

    m_messages->appendEntry(false, payload);
    return true;
}

void UdpViewModel::clearMessages()
{
    m_messages->clear();

    // 清空记录时统计同步归零
    m_rxBytes = 0;
    m_rxCount = 0;
    m_txBytes = 0;
    m_txCount = 0;
    emit statsChanged();
}

void UdpViewModel::onDataReceived(qint64 channelId, const QByteArray &data, qint64 timestampMs)
{
    m_rxBytes += data.size();
    ++m_rxCount;
    m_messages->appendEntry(true, data);
    if (m_traffic)
        m_traffic->publishBytes(m_driverKey, channelId, 0, data.size(), timestampMs);
    emit statsChanged();
}

void UdpViewModel::onStateChanged(jjcom::core::ConnectionState state, const QString &detail)
{
    if (state == jjcom::core::ConnectionState::Error)
        setStatusText(QStringLiteral("绑定失败"));
    else if (state == jjcom::core::ConnectionState::Disconnected)
        setStatusText(QStringLiteral("未绑定"));
    else if (!detail.isEmpty())
        setStatusText(detail);

    if (m_traffic)
        m_traffic->publishState(m_driverKey, state, detail);
}

void UdpViewModel::onBytesWritten(qint64 channelId, qint64 bytes)
{
    m_txBytes += bytes;
    ++m_txCount;
    if (m_traffic)
        m_traffic->publishBytesSent(m_driverKey, channelId, bytes);
    emit statsChanged();
}

void UdpViewModel::onErrorOccurred(const jjcom::core::CommunicationError &error)
{
    setLastError(error.detail.isEmpty() ? error.message : error.detail);
    if (m_traffic)
        m_traffic->publishError(m_driverKey, error);
}

void UdpViewModel::setLastError(const QString &message)
{
    if (m_lastError == message)
        return;
    m_lastError = message;
    emit lastErrorChanged();
}

void UdpViewModel::setStatusText(const QString &text)
{
    if (m_statusText == text)
        return;
    m_statusText = text;
    emit statusTextChanged();
}

} // namespace jjcom::modules::udp
