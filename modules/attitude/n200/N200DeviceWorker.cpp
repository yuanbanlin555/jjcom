#include "N200DeviceWorker.h"

#include "HiPNUCAdapter.h"
#include "HiPNUCCommander.h"

#include <QDateTime>
#include <QMetaType>
#include <QTimer>

N200DeviceWorker::N200DeviceWorker(jjcom::core::ICommunicationDriver *driver, QObject *parent)
    : QObject(parent)
    , m_driver(driver)
{
    qRegisterMetaType<MsgIMU_t>("MsgIMU_t");
    qRegisterMetaType<MsgAHRS_t>("MsgAHRS_t");
    qRegisterMetaType<MsgINSGPS_t>("MsgINSGPS_t");
    qRegisterMetaType<NavFrame>("NavFrame");

    // 解码器与本 worker 同线程，信号直连即可
    m_link = new HiPNUCLink(this);
    connect(m_link, &HiPNUCLink::hi91Ready, this, &N200DeviceWorker::onHi91);

    if (m_driver) {
        connect(m_driver, &jjcom::core::ICommunicationDriver::dataReceived,
                this, &N200DeviceWorker::onDataReceived);
        connect(m_driver, &jjcom::core::ICommunicationDriver::stateChanged,
                this, &N200DeviceWorker::onStateChanged);
    }
}

N200DeviceWorker::~N200DeviceWorker() = default;

// ==================== 串口操作 ====================

void N200DeviceWorker::openPort(const QString &name, qint32 baud)
{
    if (!m_driver)
        return;

    if (m_driver->isConnected())
        m_driver->close();

    jjcom::core::CommunicationConfig cfg;
    cfg.driverType = QStringLiteral("serial");
    cfg.params.insert(QStringLiteral("portName"), name);
    cfg.params.insert(QStringLiteral("baudRate"), baud);
    cfg.params.insert(QStringLiteral("dataBits"), 8);
    cfg.params.insert(QStringLiteral("parity"), QStringLiteral("None"));
    cfg.params.insert(QStringLiteral("stopBits"), QStringLiteral("1"));
    cfg.params.insert(QStringLiteral("flowControl"), QStringLiteral("None"));

    QString reason;
    if (!m_driver->validateConfiguration(cfg, &reason)) {
        emit portOpened(false, reason);
        return;
    }
    if (!m_driver->setConfiguration(cfg)) {
        emit portOpened(false, QStringLiteral("串口已打开，无法修改参数"));
        return;
    }

    // 新会话从零开始积分，避免接着上一台设备的姿态/速度继续算
    m_link->reset();
    m_ins.reset();
    m_asciiBuffer.clear();
    m_rawPending.clear();
    m_rawTimer.invalidate();

    // open() 失败时驱动会自行发出 stateChanged(Error)，这里不重复报错
    if (!m_driver->open())
        return;

    autoStartLog();
}

void N200DeviceWorker::closePort()
{
    if (m_driver && m_driver->isConnected())
        m_driver->close();
}

void N200DeviceWorker::writeData(const QByteArray &data)
{
    if (!m_driver || !m_driver->isConnected() || data.isEmpty())
        return;

    if (m_driver->sendData(0, data) >= 0)
        emit rawTxData(data);
}

void N200DeviceWorker::levelAttitude()
{
    writeData(HiPNUCCommander::levelAttitude());
}

void N200DeviceWorker::autoStartLog()
{
    if (!m_driver || !m_driver->isConnected())
        return;

    /* 逐条发，每条间隔 50ms，给模块足够时间处理 ASCII 命令：
     *  1) UNLOGALL             → 清掉模块开机默认输出的所有帧
     *  2) LOG DISABLE          → 全局关（先关再开）
     *  3) LOG ENABLE           → 全局开
     *  4) LOG HI91 ONTIME 0.01 → 指定 HI91 帧 100Hz 输出
     * 用定时器串行发送而不是 msleep，避免打开串口时阻塞界面线程 200ms。 */
    struct Step {
        int         delayMs;
        QByteArray  payload;
    };
    const QList<Step> steps = {
        {0,   HiPNUCCommander::unlogAll()},
        {50,  HiPNUCCommander::logEnable(false)},
        {100, HiPNUCCommander::logEnable(true)},
        {150, HiPNUCCommander::logFrame(HiPNUCCommander::MsgHi91, 100)}
    };

    for (const Step &step : steps) {
        const QByteArray payload = step.payload;
        QTimer::singleShot(step.delayMs, this, [this, payload]() {
            writeData(payload);
        });
    }
}

// ==================== 数据接收 + 协议解析 ====================

void N200DeviceWorker::onDataReceived(qint64 channelId, const QByteArray &data, qint64 timestampMs)
{
    Q_UNUSED(channelId);
    Q_UNUSED(timestampMs);

    if (data.isEmpty())
        return;

    // N200 二进制数据率很高（100Hz × 76B ≈ 7.6KB/s），rawRxData 不能逐帧 emit，
    // 否则 UI 线程被日志刷新塞满。按 10Hz / 4KB 批量投递。
    m_link->feed(data);

    m_rawPending += data;
    if (!m_rawTimer.isValid() || m_rawTimer.elapsed() >= 100 || m_rawPending.size() >= 4096) {
        emit rawRxData(m_rawPending);
        m_rawPending.clear();
        m_rawTimer.restart();
    }

    handleAscii(data);
}

void N200DeviceWorker::handleAscii(const QByteArray &data)
{
    // ASCII 回包识别
    // 注意：indexOf 找不到时返回 -1，必须显式判 >= 0，
    // 否则 while (int nl = ...) 把 -1 当真值 → 死循环卡死线程
    m_asciiBuffer += data;
    int nl = 0;
    while ((nl = m_asciiBuffer.indexOf('\n')) >= 0) {
        QByteArray line = m_asciiBuffer.left(nl).trimmed();
        m_asciiBuffer.remove(0, nl + 1);
        if (line.isEmpty())
            continue;

        // 安全门控：只有"全可打印 ASCII"才算合法回包
        bool allPrintable = true;
        for (char c : line) {
            unsigned char uc = static_cast<unsigned char>(c);
            if (uc < 0x20 && uc != '\t' && uc != '\r') { allPrintable = false; break; }
            if (uc >= 0x7F) { allPrintable = false; break; }
        }
        if (!allPrintable)
            continue;

        const QString text = QString::fromLatin1(line);
        emit asciiLog(text);

        if (HiPNUCCommander::isAck(text))
            emit cmdAck();
        else if (HiPNUCCommander::isError(text))
            emit cmdError();
    }

    // 二进制流里 0x0A 很少出现，防止 m_asciiBuffer 无限膨胀
    if (m_asciiBuffer.size() > 8192)
        m_asciiBuffer.clear();
}

void N200DeviceWorker::onStateChanged(jjcom::core::ConnectionState state, const QString &detail)
{
    switch (state) {
    case jjcom::core::ConnectionState::Connecting:
        emit statusMessage(QStringLiteral("正在打开串口…"));
        break;
    case jjcom::core::ConnectionState::Connected:
        m_wasConnected = true;
        emit portOpened(true, detail.isEmpty() ? QStringLiteral("已连接") : detail);
        break;
    case jjcom::core::ConnectionState::Error:
        m_wasConnected = false;
        emit portOpened(false, detail);
        break;
    case jjcom::core::ConnectionState::Disconnecting:
        emit statusMessage(QStringLiteral("正在关闭串口…"));
        break;
    case jjcom::core::ConnectionState::Disconnected:
        emit statusMessage(detail.isEmpty() ? QStringLiteral("串口已关闭") : detail);
        if (m_wasConnected) {
            m_wasConnected = false;
            emit portClosed();
        }
        break;
    }
}

void N200DeviceWorker::onHi91(const hi91_t &imu)
{
    const MsgIMU_t   imuMsg  = HiPNUCAdapter::toMsgIMU(imu);
    const MsgAHRS_t  ahrsMsg = HiPNUCAdapter::toMsgAHRS(imu);
    const MsgINSGPS_t insMsg = m_ins.update(imu);

    emit imuDataReady(imuMsg);
    emit ahrsDataReady(ahrsMsg);
    emit insgpsDataReady(insMsg);

    // ---- 统一快照：字段语义与 FDI 一致，GPS 部分恒为无效 ----
    NavFrame f{};
    f.timestamp_us = imuMsg.timestamp;
    f.device_type  = 1;          // N200Pro
    f.gps_valid    = 0;          // 物理无 GPS
    f.gps_fix_status = 0;
    f.lat_rad = 0.0;
    f.lon_rad = 0.0;

    f.gyro[0] = imuMsg.gyro_x;  f.gyro[1] = imuMsg.gyro_y;  f.gyro[2] = imuMsg.gyro_z;
    f.accel[0] = imuMsg.accel_x; f.accel[1] = imuMsg.accel_y; f.accel[2] = imuMsg.accel_z;
    f.mag[0] = imuMsg.mag_x;    f.mag[1] = imuMsg.mag_y;    f.mag[2] = imuMsg.mag_z;
    f.temperature_c = imuMsg.imu_temperature;
    f.pressure_pa   = imuMsg.pressure;

    f.roll    = ahrsMsg.roll;
    f.pitch   = ahrsMsg.pitch;
    f.heading = ahrsMsg.heading;
    f.quat[0] = ahrsMsg.Q1; f.quat[1] = ahrsMsg.Q2;
    f.quat[2] = ahrsMsg.Q3; f.quat[3] = ahrsMsg.Q4;

    f.vel_ned[0] = insMsg.velocity_north;
    f.vel_ned[1] = insMsg.velocity_east;
    f.vel_ned[2] = insMsg.velocity_down;
    f.body_vel[0] = insMsg.body_vel_x;
    f.body_vel[1] = insMsg.body_vel_y;
    f.body_vel[2] = insMsg.body_vel_z;
    f.accel_ned[0] = insMsg.acceleration_north;
    f.accel_ned[1] = insMsg.acceleration_east;
    f.accel_ned[2] = insMsg.acceleration_down;
    f.body_accel[0] = insMsg.body_accel_x;
    f.body_accel[1] = insMsg.body_accel_y;
    f.body_accel[2] = insMsg.body_accel_z;
    f.pos_ned[0] = insMsg.location_north;
    f.pos_ned[1] = insMsg.location_east;
    f.pos_ned[2] = insMsg.location_down;
    f.pressure_alt_m = insMsg.pressure_altitude;

    emit navFrameReady(f);
}
