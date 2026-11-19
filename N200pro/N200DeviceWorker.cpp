#include "N200DeviceWorker.h"
#include "HiPNUCAdapter.h"
#include "HiPNUCCommander.h"

#include <QMetaType>
#include <QThread>

N200DeviceWorker::N200DeviceWorker(QObject *parent)
    : QObject(parent)
{
    qRegisterMetaType<MsgIMU_t>("MsgIMU_t");
    qRegisterMetaType<MsgAHRS_t>("MsgAHRS_t");
    qRegisterMetaType<MsgINSGPS_t>("MsgINSGPS_t");
    qRegisterMetaType<NavFrame>("NavFrame");

    // 解码器与本 worker 同线程，信号直连即可
    m_link = new HiPNUCLink(this);
    connect(m_link, &HiPNUCLink::hi91Ready, this, &N200DeviceWorker::onHi91);
}

N200DeviceWorker::~N200DeviceWorker()
{
    if (m_serial && m_serial->isOpen())
        m_serial->close();
    delete m_serial;
}

// ==================== 串口操作（在工作线程执行）====================

void N200DeviceWorker::openPort(const QString &name, qint32 baud)
{
    if (!m_serial)
        m_serial = new QSerialPort(this);

    if (m_serial->isOpen())
        m_serial->close();

    m_serial->setPortName(name);
    m_serial->setBaudRate(baud);
    m_serial->setDataBits(QSerialPort::Data8);
    m_serial->setParity(QSerialPort::NoParity);
    m_serial->setStopBits(QSerialPort::OneStop);
    m_serial->setFlowControl(QSerialPort::NoFlowControl);

    if (!m_serial->open(QIODevice::ReadWrite))
    {
        emit portOpened(false, m_serial->errorString());
        return;
    }

    connect(m_serial, &QSerialPort::readyRead, this, &N200DeviceWorker::onReadyRead);

    // 新会话从零开始积分，避免接着上一台设备的姿态/速度继续算
    m_link->reset();
    m_ins.reset();
    m_asciiBuffer.clear();
    m_rawPending.clear();
    m_rawTimer.invalidate();

    // 自动下发 LOG 配置，用户不用手动点按钮
    autoStartLog();

    emit portOpened(true, name);
}

void N200DeviceWorker::closePort()
{
    if (m_serial && m_serial->isOpen())
    {
        disconnect(m_serial, &QSerialPort::readyRead, this, &N200DeviceWorker::onReadyRead);
        m_serial->close();
        emit portClosed();
    }
}

void N200DeviceWorker::writeData(const QByteArray &data)
{
    if (m_serial && m_serial->isOpen())
    {
        m_serial->write(data);
        emit rawTxData(data);
    }
}

void N200DeviceWorker::autoStartLog()
{
    if (!m_serial || !m_serial->isOpen())
        return;

    /* 逐条发，每条间隔 50ms，给模块足够时间处理 ASCII 命令：
     *  1) UNLOGALL            → 清掉模块开机默认输出的所有帧
     *  2) LOG DISABLE         → 全局关（先关再开）
     *  3) LOG ENABLE          → 全局开
     *  4) LOG HI91 ONTIME 0.01 → 指定 HI91 帧 100Hz 输出 */
    QThread::msleep(50); writeData(HiPNUCCommander::unlogAll());
    QThread::msleep(50); writeData(HiPNUCCommander::logEnable(false));
    QThread::msleep(50); writeData(HiPNUCCommander::logEnable(true));
    QThread::msleep(50); writeData(HiPNUCCommander::logFrame(HiPNUCCommander::MsgHi91, 100));
}

// ==================== 数据接收 + 协议解析 ====================

void N200DeviceWorker::onReadyRead()
{
    if (!m_serial)
        return;

    QByteArray data = m_serial->readAll();
    if (data.isEmpty())
        return;

    // N200 二进制数据率很高（100Hz × 76B ≈ 7.6KB/s），rawRxData 不能逐帧 emit，
    // 否则 UI 线程被日志刷新塞满 → 看起来像卡死、关不掉串口。

    // 1) 二进制帧解析（5A A5 开头）
    m_link->feed(data);

    // 2) 原始数据视图：按 10Hz / 4KB 批量投递
    m_rawPending += data;
    if (!m_rawTimer.isValid() || m_rawTimer.elapsed() >= 100 || m_rawPending.size() >= 4096) {
        emit rawRxData(m_rawPending);
        m_rawPending.clear();
        m_rawTimer.restart();
    }

    // 3) ASCII 回包识别
    //    注意：indexOf 找不到时返回 -1，必须显式判 >= 0，
    //    否则 while (int nl = ...) 把 -1 当真值 → 死循环卡死工作线程
    m_asciiBuffer += data;
    int nl = 0;
    while ((nl = m_asciiBuffer.indexOf('\n')) >= 0) {
        QByteArray line = m_asciiBuffer.left(nl).trimmed();
        m_asciiBuffer.remove(0, nl + 1);
        if (line.isEmpty()) continue;

        // 安全门控：只有"全可打印 ASCII"才算合法回包
        bool allPrintable = true;
        for (char c : line) {
            unsigned char uc = static_cast<unsigned char>(c);
            if (uc < 0x20 && uc != '\t' && uc != '\r') { allPrintable = false; break; }
            if (uc >= 0x7F) { allPrintable = false; break; }
        }
        if (!allPrintable) continue;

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

void N200DeviceWorker::onHi91(const hi91_t &imu)
{
    const MsgIMU_t  imuMsg  = HiPNUCAdapter::toMsgIMU(imu);
    const MsgAHRS_t ahrsMsg = HiPNUCAdapter::toMsgAHRS(imu);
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
