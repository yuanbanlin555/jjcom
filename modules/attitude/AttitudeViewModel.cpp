#include "modules/attitude/AttitudeViewModel.h"

#include "modules/attitude/n200/N200DeviceWorker.h"
#include "core/communication/CommunicationDriverFactory.h"
#include "core/config/ConfigService.h"
#include "core/logger/Logger.h"
#include "core/platform/SerialPortEnumerator.h"
#include "services/GlobalTrafficService.h"

#include <QDateTime>
#include <QtMath>

#include <cmath>

namespace jjcom::modules::attitude {

namespace {
constexpr double kRad2Deg = 57.29577951308232;   // 180 / π
constexpr int    kMaxLogLines = 200;
constexpr int    kUiIntervalMs = 33;              // 30Hz 刷新，避免 100Hz 数据把 Canvas 拖满
}

AttitudeViewModel::AttitudeViewModel(jjcom::core::CommunicationDriverFactory *factory,
                                     jjcom::services::GlobalTrafficService *traffic,
                                     jjcom::core::ConfigService *config,
                                     QObject *parent)
    : QObject(parent)
    , m_traffic(traffic)
    , m_config(config)
{
    // 串口驱动由工厂提供（SerialModule 初始化时注册），本模块不直接依赖串口模块
    m_driver = factory ? factory->create(QStringLiteral("serial"), this) : nullptr;

    // 注册到数据监控：监控页会多出 attitude#0 这一路，能看到收发字节/包数/连接状态
    if (m_traffic)
        m_traffic->registerDriverKey(m_driverKey);

    if (!m_driver) {
        setStatusText(QStringLiteral("串口驱动未注册"));
        setLastError(QStringLiteral("未找到 serial 驱动，请检查 SerialModule 是否已初始化"));
        jjcom::core::Logger::instance().error(
            QStringLiteral("attitude"), QStringLiteral("驱动工厂中没有 serial 类型"));
    } else {
        m_worker = new N200DeviceWorker(m_driver, this);
        connect(m_worker, &N200DeviceWorker::navFrameReady,
                this, &AttitudeViewModel::onNavFrame);
        connect(m_worker, &N200DeviceWorker::portOpened,
                this, &AttitudeViewModel::onPortOpened);
        connect(m_worker, &N200DeviceWorker::portClosed,
                this, &AttitudeViewModel::onPortClosed);
        connect(m_worker, &N200DeviceWorker::statusMessage,
                this, &AttitudeViewModel::onStatusMessage);
        connect(m_worker, &N200DeviceWorker::asciiLog,
                this, &AttitudeViewModel::onAsciiLog);
        connect(m_worker, &N200DeviceWorker::cmdAck, this, &AttitudeViewModel::onCmdAck);
        connect(m_worker, &N200DeviceWorker::cmdError, this, &AttitudeViewModel::onCmdError);
        connect(m_worker, &N200DeviceWorker::rawTxData, this, &AttitudeViewModel::onRawTx);
        connect(m_driver, &jjcom::core::ICommunicationDriver::errorOccurred,
                this, &AttitudeViewModel::onDriverError);
        connect(m_driver, &jjcom::core::ICommunicationDriver::dataReceived,
                this, &AttitudeViewModel::onDriverBytes);
        // 驱动的每一次状态迁移都同步到数据监控，避免"连过又断"这类状态漏记
        connect(m_driver, &jjcom::core::ICommunicationDriver::stateChanged,
                this, [this](jjcom::core::ConnectionState state, const QString &detail) {
                    if (m_traffic)
                        m_traffic->publishState(m_driverKey, state, detail);
                });
    }

    m_uiTimer.setInterval(kUiIntervalMs);
    m_uiTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_uiTimer, &QTimer::timeout, this, &AttitudeViewModel::applyLatest);
    m_uiTimer.start();

    m_rateTimer.setInterval(1000);
    connect(&m_rateTimer, &QTimer::timeout, this, &AttitudeViewModel::updateFrameRate);
    m_rateTimer.start();

    refreshPorts();
    loadSettings();
}

AttitudeViewModel::~AttitudeViewModel()
{
    m_uiTimer.stop();
    m_rateTimer.stop();
    if (m_driver && m_driver->isConnected())
        m_driver->close();

    // worker 持有 m_driver 的裸指针，必须先于驱动销毁；
    // 两者都是本对象的子对象，默认按创建顺序析构会把驱动先删掉，导致悬空指针。
    delete m_worker;
    m_worker = nullptr;

    if (m_traffic)
        m_traffic->unregisterDriverKey(m_driverKey);
}

// ==================== 端口参数 ====================

void AttitudeViewModel::setPortName(const QString &name)
{
    if (m_portName == name)
        return;
    m_portName = name;
    saveSetting(QStringLiteral("port"), name);
    emit portNameChanged();
}

void AttitudeViewModel::setBaudRate(int baud)
{
    if (m_baudRate == baud || baud <= 0)
        return;
    m_baudRate = baud;
    saveSetting(QStringLiteral("baud"), baud);
    emit baudRateChanged();
}

void AttitudeViewModel::saveSetting(const QString &key, const QVariant &value)
{
    if (!m_config || m_loading)
        return;
    m_config->setValue(QStringLiteral("modules/attitude/%1").arg(key), value);
}

void AttitudeViewModel::loadSettings()
{
    if (!m_config)
        return;

    m_loading = true;
    setBaudRate(m_config->value(QStringLiteral("modules/attitude/baud"), 921600).toInt());
    const QString port = m_config->value(QStringLiteral("modules/attitude/port")).toString();
    if (!m_ports.isEmpty() && m_ports.contains(port))
        setPortName(port);
    m_loading = false;
}

void AttitudeViewModel::refreshPorts()
{
    const QList<jjcom::core::SerialPortInfo> infos =
        jjcom::core::SerialPortEnumerator::availablePorts();

    QStringList ports;
    QStringList labels;
    ports.reserve(infos.size());
    labels.reserve(infos.size());
    for (const jjcom::core::SerialPortInfo &info : infos) {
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

    jjcom::core::Logger::instance().info(
        QStringLiteral("attitude"),
        QStringLiteral("可用串口: %1")
            .arg(m_ports.isEmpty() ? QStringLiteral("无") : m_portLabels.join(QStringLiteral(", "))));
}

// ==================== 连接控制 ====================

bool AttitudeViewModel::openPort()
{
    if (!m_worker || !m_driver) {
        setLastError(QStringLiteral("串口驱动未注册"));
        return false;
    }
    if (m_connected)
        return true;
    if (m_portName.isEmpty()) {
        setLastError(QStringLiteral("未检测到可用串口，请连接设备后点击刷新"));
        return false;
    }

    m_lastError.clear();
    emit lastErrorChanged();

    m_frameCount = 0;
    m_framesSinceTick = 0;
    m_frameRate = 0.0;
    m_hasFrame = false;
    emit statsChanged();

    m_worker->openPort(m_portName, m_baudRate);
    return m_driver->isConnected();
}

void AttitudeViewModel::closePort()
{
    if (m_worker)
        m_worker->closePort();
}

void AttitudeViewModel::levelAttitude()
{
    if (!m_worker || !m_connected)
        return;
    m_worker->levelAttitude();
    appendLog(QStringLiteral("已发送校平命令 CONFIG ATT RST 3"));
}

void AttitudeViewModel::clearLog()
{
    if (m_logLines.isEmpty())
        return;
    m_logLines.clear();
    emit logChanged();
}

// ==================== 数据 ====================

void AttitudeViewModel::onNavFrame(const NavFrame &frame)
{
    m_latest = frame;
    m_hasFrame = true;
    ++m_frameCount;
    ++m_framesSinceTick;

    if (!m_dataValid)
        setDataValid(true);
}

void AttitudeViewModel::applyLatest()
{
    if (!m_hasFrame)
        return;
    m_hasFrame = false;

    double heading = std::fmod(static_cast<double>(m_latest.heading) * kRad2Deg, 360.0);
    if (heading < 0.0)
        heading += 360.0;

    m_heading = heading;
    m_pitch   = static_cast<double>(m_latest.pitch) * kRad2Deg;
    m_roll    = static_cast<double>(m_latest.roll) * kRad2Deg;

    m_quatW = m_latest.quat[0];
    m_quatX = m_latest.quat[1];
    m_quatY = m_latest.quat[2];
    m_quatZ = m_latest.quat[3];

    // 内部是 rad/s，界面按 °/s 展示更直观
    m_gyroX = static_cast<double>(m_latest.gyro[0]) * kRad2Deg;
    m_gyroY = static_cast<double>(m_latest.gyro[1]) * kRad2Deg;
    m_gyroZ = static_cast<double>(m_latest.gyro[2]) * kRad2Deg;

    m_accelX = m_latest.accel[0];
    m_accelY = m_latest.accel[1];
    m_accelZ = m_latest.accel[2];

    // 内部 mG，界面 µT（1 µT = 10 mG）
    m_magX = m_latest.mag[0] / 10.0;
    m_magY = m_latest.mag[1] / 10.0;
    m_magZ = m_latest.mag[2] / 10.0;

    m_temperature = m_latest.temperature_c;
    m_pressure    = m_latest.pressure_pa / 100.0;   // Pa -> hPa

    emit attitudeChanged();
    emit imuChanged();
    emit environmentChanged();
    emit statsChanged();
}

void AttitudeViewModel::updateFrameRate()
{
    m_frameRate = static_cast<double>(m_framesSinceTick);
    m_framesSinceTick = 0;
    emit statsChanged();
}

// ==================== 驱动/设备消息 ====================

void AttitudeViewModel::onPortOpened(bool success, const QString &msg)
{
    if (m_traffic) {
        m_traffic->publishState(m_driverKey,
                                success ? jjcom::core::ConnectionState::Connected
                                        : jjcom::core::ConnectionState::Error,
                                msg);
    }

    if (m_connected != success) {
        m_connected = success;
        emit connectedChanged();
    }

    if (success) {
        setLastError(QString());
        setStatusText(msg.isEmpty() ? QStringLiteral("已连接") : msg);
        setDataValid(false);
        appendLog(QStringLiteral("串口已打开，已自动下发 UNLOGALL / LOG HI91 ONTIME 0.01"));
    } else {
        setStatusText(QStringLiteral("打开失败"));
        setDataValid(false);
        if (!msg.isEmpty())
            setLastError(msg);
    }
}

void AttitudeViewModel::onPortClosed()
{
    if (m_traffic) {
        m_traffic->publishState(m_driverKey, jjcom::core::ConnectionState::Disconnected,
                                QStringLiteral("串口已关闭"));
    }

    if (m_connected) {
        m_connected = false;
        emit connectedChanged();
    }
    setDataValid(false);
    setStatusText(QStringLiteral("未打开"));
    m_frameRate = 0.0;
    m_framesSinceTick = 0;
    emit statsChanged();
}

void AttitudeViewModel::onStatusMessage(const QString &msg)
{
    if (!msg.isEmpty())
        setStatusText(msg);
}

void AttitudeViewModel::onAsciiLog(const QString &line)
{
    appendLog(line);
}

void AttitudeViewModel::onCmdAck()
{
    setLastError(QString());
}

void AttitudeViewModel::onCmdError()
{
    setLastError(QStringLiteral("模块返回 ERR，配置命令可能不被固件支持"));
}

void AttitudeViewModel::onDriverError(const jjcom::core::CommunicationError &error)
{
    setLastError(error.detail.isEmpty() ? error.message : error.detail);
    if (m_traffic)
        m_traffic->publishError(m_driverKey, error);
}

void AttitudeViewModel::onDriverBytes(qint64 channelId, const QByteArray &data, qint64 timestampMs)
{
    if (!m_traffic || data.isEmpty())
        return;
    m_traffic->publishBytes(m_driverKey, channelId, 0, data.size(), timestampMs);
}

void AttitudeViewModel::onRawTx(const QByteArray &data)
{
    if (!m_traffic || data.isEmpty())
        return;
    m_traffic->publishBytesSent(m_driverKey, 0, data.size());
}

// ==================== 内部工具 ====================

void AttitudeViewModel::setStatusText(const QString &text)
{
    if (m_statusText == text)
        return;
    m_statusText = text;
    emit statusTextChanged();
}

void AttitudeViewModel::setLastError(const QString &message)
{
    if (m_lastError == message)
        return;
    m_lastError = message;
    emit lastErrorChanged();
}

void AttitudeViewModel::setDataValid(bool valid)
{
    if (m_dataValid == valid)
        return;
    m_dataValid = valid;
    emit dataValidChanged();
}

void AttitudeViewModel::appendLog(const QString &line)
{
    const QString stamped = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"))
                            + QStringLiteral("  ") + line;
    m_logLines.append(stamped);
    while (m_logLines.size() > kMaxLogLines)
        m_logLines.removeFirst();
    emit logChanged();
}

} // namespace jjcom::modules::attitude
