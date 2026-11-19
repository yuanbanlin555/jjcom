#ifndef JJCOM_MODULES_ATTITUDE_N200_N200DEVICEWORKER_H
#define JJCOM_MODULES_ATTITUDE_N200_N200DEVICEWORKER_H

#include <QObject>
#include <QByteArray>
#include <QElapsedTimer>

#include "nav_types.h"
#include "HiPNUCLink.h"
#include "HiPNUCInsEstimator.h"

#include "core/interfaces/ICommunicationDriver.h"

/**
 * @brief N200Pro（HiPNUC HI13）设备驱动
 *
 * 职责边界：串口收发 + HI91 帧解析 + 填公共结构体，不含任何 UI。
 *   下行：ASCII 配置命令（UNLOGALL / LOG HI91 ONTIME ...）
 *   上行：0x91 二进制帧 -> MsgIMU_t / MsgAHRS_t / MsgINSGPS_t / NavFrame
 *
 * 与原 N200pro 工程的区别：传输层不再使用 Qt SerialPort（本机未安装该模块），
 * 改为注入 jjcom 的 ICommunicationDriver（当前为 Win32 串口驱动 SerialDriver）。
 * 解析、换算、积分逻辑与原工程一致。
 *
 * 输出的信号供不同消费方使用：
 *   - imuDataReady / ahrsDataReady / insgpsDataReady：与 FDI 同构
 *   - navFrameReady：设备无关的统一快照（姿态仪表直接消费这一个）
 *   - rawRx/rawTx/asciiLog/cmdAck/cmdError/portOpened/portClosed：串口杂项
 *
 * 注意：本设备物理上没有 GPS，因此 NavFrame.gps_valid 恒为 0、经纬度恒为 0。
 */
class N200DeviceWorker : public QObject
{
    Q_OBJECT
public:
    explicit N200DeviceWorker(jjcom::core::ICommunicationDriver *driver, QObject *parent = nullptr);
    ~N200DeviceWorker() override;

    jjcom::core::ICommunicationDriver *driver() const { return m_driver; }

public slots:
    void openPort(const QString &name, qint32 baud);
    void closePort();
    void writeData(const QByteArray &data);

    /// CONFIG ATT RST 3：自动校平（执行时模块必须静止）
    void levelAttitude();

signals:
    void imuDataReady(MsgIMU_t data);
    void ahrsDataReady(MsgAHRS_t data);
    void insgpsDataReady(MsgINSGPS_t data);
    void navFrameReady(NavFrame frame);

    void rawRxData(const QByteArray &data);
    void rawTxData(const QByteArray &data);

    void asciiLog(const QString &line);
    void cmdAck();
    void cmdError();

    void portOpened(bool success, const QString &msg);
    void portClosed();
    void statusMessage(const QString &msg);

private slots:
    void onDataReceived(qint64 channelId, const QByteArray &data, qint64 timestampMs);
    void onStateChanged(jjcom::core::ConnectionState state, const QString &detail);
    void onHi91(const hi91_t &imu);

private:
    void autoStartLog();
    void handleAscii(const QByteArray &data);

    jjcom::core::ICommunicationDriver *m_driver = nullptr;
    HiPNUCLink *m_link = nullptr;
    HiPNUCInsEstimator m_ins;

    QByteArray m_asciiBuffer;
    QByteArray m_rawPending;
    QElapsedTimer m_rawTimer;
    bool m_wasConnected = false;
};

#endif // JJCOM_MODULES_ATTITUDE_N200_N200DEVICEWORKER_H
