#include "modules/serial/SerialViewModel.h"

#include "modules/serial/SerialDriver.h"
#include "core/codec/DataCodec.h"
#include "core/config/ConfigService.h"
#include "core/logger/Logger.h"
#include "services/GlobalTrafficService.h"

#include <QDateTime>

namespace jjcom::modules::serial {

SerialViewModel::SerialViewModel(jjcom::services::GlobalTrafficService *traffic,
                                 jjcom::core::ConfigService *config,
                                 const QString &sessionKey,
                                 QObject *parent)
    : QObject(parent)
    , m_driver(std::make_unique<SerialDriver>())
    , m_messages(std::make_unique<jjcom::models::MessageLogModel>())
    , m_traffic(traffic)
    , m_config(config)
    , m_sessionKey(sessionKey)
    , m_driverKey(sessionKey.isEmpty() ? QStringLiteral("serial#0") : sessionKey)
{
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::dataReceived,
            this, &SerialViewModel::onDataReceived);
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::stateChanged,
            this, &SerialViewModel::onStateChanged);
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::bytesWritten,
            this, &SerialViewModel::onBytesWritten);
    connect(m_driver.get(), &jjcom::core::ICommunicationDriver::errorOccurred,
            this, &SerialViewModel::onErrorOccurred);

    refreshPorts();

    // 恢复上一次使用的参数，避免每次启动都回到默认值
    loadSettings();

    if (m_traffic)
        m_traffic->registerDriverKey(m_driverKey);
}

SerialViewModel::~SerialViewModel()
{
    if (m_driver)
        m_driver->close();
    if (m_traffic)
        m_traffic->unregisterDriverKey(m_driverKey);
}

void SerialViewModel::setPortName(const QString &name)
{
    if (m_portName == name)
        return;
    m_portName = name;
    saveSetting(QStringLiteral("port"), name);
    emit portNameChanged();
}

void SerialViewModel::setBaudRate(int baud)
{
    if (m_baudRate == baud || baud <= 0)
        return;
    m_baudRate = baud;
    saveSetting(QStringLiteral("baud"), baud);
    emit baudRateChanged();
}

void SerialViewModel::setDataBits(int bits)
{
    if (m_dataBits == bits || bits < 5 || bits > 8)
        return;
    m_dataBits = bits;
    saveSetting(QStringLiteral("dataBits"), bits);
    emit dataBitsChanged();
}

void SerialViewModel::setParity(const QString &parity)
{
    if (m_parity == parity)
        return;
    m_parity = parity;
    saveSetting(QStringLiteral("parity"), parity);
    emit parityChanged();
}

void SerialViewModel::setStopBits(const QString &stopBits)
{
    if (m_stopBits == stopBits)
        return;
    m_stopBits = stopBits;
    saveSetting(QStringLiteral("stopBits"), stopBits);
    emit stopBitsChanged();
}

void SerialViewModel::setFlowControl(const QString &flow)
{
    if (m_flowControl == flow)
        return;
    m_flowControl = flow;
    saveSetting(QStringLiteral("flowControl"), flow);
    emit flowControlChanged();
}

void SerialViewModel::setHexDisplay(bool hex)
{
    if (m_hexDisplay == hex)
        return;
    m_hexDisplay = hex;
    m_messages->setHexMode(hex);
    saveSetting(QStringLiteral("hexDisplay"), hex);
    emit hexDisplayChanged();
}

void SerialViewModel::setHexSend(bool hex)
{
    if (m_hexSend == hex)
        return;
    m_hexSend = hex;
    saveSetting(QStringLiteral("hexSend"), hex);
    emit hexSendChanged();
}

void SerialViewModel::saveSetting(const QString &key, const QVariant &value)
{
    if (!m_config || m_loading)
        return;
    m_config->setValue(QStringLiteral("modules/serial/%1/%2").arg(m_sessionKey, key), value);
}

void SerialViewModel::loadSettings()
{
    if (!m_config)
        return;

    const QString base = QStringLiteral("modules/serial/%1/").arg(m_sessionKey);

    // 批量加载期间不回写配置，否则会把默认值覆盖掉已保存的值
    m_loading = true;
    setBaudRate(m_config->value(base + QStringLiteral("baud"), 115200).toInt());
    setDataBits(m_config->value(base + QStringLiteral("dataBits"), 8).toInt());
    setParity(m_config->value(base + QStringLiteral("parity"), QStringLiteral("None")).toString());
    setStopBits(m_config->value(base + QStringLiteral("stopBits"), QStringLiteral("1")).toString());
    setFlowControl(m_config->value(base + QStringLiteral("flowControl"),
                                   QStringLiteral("None")).toString());
    setHexDisplay(m_config->value(base + QStringLiteral("hexDisplay"), false).toBool());
    setHexSend(m_config->value(base + QStringLiteral("hexSend"), false).toBool());

    // 上次的串口若已不存在，退回第一个可用端口（refreshPorts 已兜底，这里不再写回不存在的端口）
    const QString port = m_config->value(base + QStringLiteral("port")).toString();
    if (!m_ports.isEmpty() && m_ports.contains(port))
        setPortName(port);
    m_loading = false;
}

void SerialViewModel::refreshPorts()
{
    const QList<SerialDriver::PortInfo> infos = SerialDriver::availablePortInfos();

    QStringList ports;
    QStringList labels;
    ports.reserve(infos.size());
    labels.reserve(infos.size());
    for (const SerialDriver::PortInfo &info : infos) {
        ports.append(info.portName);
        labels.append(info.description.isEmpty() ? info.portName : info.description);
    }

    if (ports != m_ports || labels != m_portLabels) {
        m_ports = ports;
        m_portLabels = labels;
        emit availablePortsChanged();
    }
    if (m_portName.isEmpty() || !m_ports.contains(m_portName))
        setPortName(m_ports.value(0));

    jjcom::core::Logger::instance().info(QStringLiteral("serial"),
                                         QStringLiteral("可用串口: %1")
                                             .arg(m_ports.isEmpty() ? QStringLiteral("无")
                                                                    : m_portLabels.join(QStringLiteral(", "))));
}

bool SerialViewModel::openPort()
{
    if (m_connected)
        return true;
    if (m_portName.isEmpty()) {
        setLastError(QStringLiteral("未检测到可用串口，请连接设备后点击刷新"));
        return false;
    }

    jjcom::core::CommunicationConfig cfg;
    cfg.driverType = QStringLiteral("serial");
    cfg.params.insert(QStringLiteral("portName"), m_portName);
    cfg.params.insert(QStringLiteral("baudRate"), m_baudRate);
    cfg.params.insert(QStringLiteral("dataBits"), m_dataBits);
    cfg.params.insert(QStringLiteral("parity"), m_parity);
    cfg.params.insert(QStringLiteral("stopBits"), m_stopBits);
    cfg.params.insert(QStringLiteral("flowControl"), m_flowControl);

    QString reason;
    if (!m_driver->validateConfiguration(cfg, &reason)) {
        setLastError(reason);
        return false;
    }
    if (!m_driver->setConfiguration(cfg)) {
        setLastError(QStringLiteral("串口已打开，无法修改参数"));
        return false;
    }
    m_lastError.clear();
    if (!m_driver->open()) {
        if (m_lastError.isEmpty())
            setLastError(QStringLiteral("串口打开失败"));
        return false;
    }
    return true;
}

void SerialViewModel::closePort()
{
    if (!m_connected)
        return;
    m_driver->close();
}

bool SerialViewModel::sendText(const QString &text)
{
    if (!m_connected) {
        setLastError(QStringLiteral("串口未打开，无法发送数据"));
        return false;
    }

    QByteArray payload;
    if (m_hexSend) {
        payload = jjcom::core::parseHexString(text);
        if (payload.isEmpty()) {
            setLastError(QStringLiteral("HEX 格式无效，示例：AA BB 01"));
            return false;
        }
    } else {
        if (text.isEmpty()) {
            setLastError(QStringLiteral("发送内容为空"));
            return false;
        }
        payload = text.toUtf8();
    }

    if (m_driver->sendData(0, payload) < 0) {
        setLastError(QStringLiteral("发送失败，串口可能已断开"));
        return false;
    }

    m_messages->appendEntry(false, payload);
    return true;
}

void SerialViewModel::clearMessages()
{
    m_messages->clear();

    // 清空记录时统计同步归零，否则累计值与列表内容对不上
    m_rxBytes = 0;
    m_rxCount = 0;
    m_txBytes = 0;
    m_txCount = 0;
    emit statsChanged();
}

void SerialViewModel::onDataReceived(qint64 channelId, const QByteArray &data, qint64 timestampMs)
{
    Q_UNUSED(channelId);
    Q_UNUSED(timestampMs);

    m_rxBytes += data.size();
    ++m_rxCount;
    m_messages->appendEntry(true, data);
    if (m_traffic)
        m_traffic->publishBytes(m_driverKey, channelId, 0, data.size(), timestampMs);
    emit statsChanged();
}

void SerialViewModel::onStateChanged(jjcom::core::ConnectionState state, const QString &detail)
{
    const bool nowConnected = (state == jjcom::core::ConnectionState::Connected);
    if (m_connected != nowConnected) {
        m_connected = nowConnected;
        emit connectedChanged();
    }

    if (m_traffic)
        m_traffic->publishState(m_driverKey, state, detail);

    switch (state) {
    case jjcom::core::ConnectionState::Connected:
        setStatusText(detail.isEmpty() ? QStringLiteral("已连接") : detail);
        break;
    case jjcom::core::ConnectionState::Error:
        setStatusText(QStringLiteral("打开失败"));
        break;
    case jjcom::core::ConnectionState::Disconnected:
        setStatusText(QStringLiteral("未打开"));
        break;
    default:
        if (!detail.isEmpty())
            setStatusText(detail);
        break;
    }
}

void SerialViewModel::onBytesWritten(qint64 channelId, qint64 bytes)
{
    m_txBytes += bytes;
    ++m_txCount;
    if (m_traffic)
        m_traffic->publishBytesSent(m_driverKey, channelId, bytes);
    emit statsChanged();
}

void SerialViewModel::onErrorOccurred(const jjcom::core::CommunicationError &error)
{
    setLastError(error.detail.isEmpty() ? error.message : error.detail);
    if (m_traffic)
        m_traffic->publishError(m_driverKey, error);
}

void SerialViewModel::setLastError(const QString &message)
{
    if (m_lastError == message)
        return;
    m_lastError = message;
    emit lastErrorChanged();
}

void SerialViewModel::setStatusText(const QString &text)
{
    if (m_statusText == text)
        return;
    m_statusText = text;
    emit statusTextChanged();
}

} // namespace jjcom::modules::serial
