#ifndef N200DEVICEWORKER_H
#define N200DEVICEWORKER_H

#include <QObject>
#include <QSerialPort>
#include <QByteArray>
#include <QElapsedTimer>

#include "nav_types.h"
#include "HiPNUCLink.h"
#include "HiPNUCInsEstimator.h"

/**
 * @brief N200Pro（HiPNUC HI13）设备驱动
 *
 * 职责边界：只管串口 + 协议解析 + 填公共结构体，不含任何 UI。
 *   下行：ASCII 配置命令（UNLOGALL / LOG HI91 ONTIME ...）
 *   上行：0x91 二进制帧 -> MsgIMU_t / MsgAHRS_t / MsgINSGPS_t / NavFrame
 *
 * 输出的三类信号供不同消费方使用：
 *   - imuDataReady / ahrsDataReady / insgpsDataReady：与 FDI 同构，主框架直接复用显示逻辑
 *   - navFrameReady：设备无关的统一快照（其他项目接入只认这一个即可）
 *   - rawRx/rawTx/asciiLog/cmdAck/cmdError/portOpened/portClosed：串口杂项
 *
 * 注意：本设备物理上没有 GPS，因此 NavFrame.gps_valid 恒为 0、经纬度恒为 0。
 */
class N200DeviceWorker : public QObject
{
    Q_OBJECT

public:
    explicit N200DeviceWorker(QObject *parent = nullptr);
    ~N200DeviceWorker() override;

public slots:
    void openPort(const QString &name, qint32 baud);
    void closePort();
    void writeData(const QByteArray &data);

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
    void onReadyRead();
    void onHi91(const hi91_t &imu);

private:
    void autoStartLog();

    QSerialPort *m_serial = nullptr;
    HiPNUCLink *m_link = nullptr;
    HiPNUCInsEstimator m_ins;

    QByteArray m_asciiBuffer;
    QByteArray m_rawPending;
    QElapsedTimer m_rawTimer;
};

#endif // N200DEVICEWORKER_H
