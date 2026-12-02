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
    // 声明成 slot：既能在本线程被直接调用，也能被 invokeMethod 跨线程排队调用
    void openPort(const QString &name, qint32 baud);   // 打开串口 + 自动下发配置命令
    void closePort();
    void writeData(const QByteArray &data);            // 直接写 ASCII 命令

    /// CONFIG ATT RST 3：自动校平（执行时模块必须静止）
    void levelAttitude();

signals:
    // 三种"与 FDI 同构"的原始数据，保留给以后需要细节的消费方
    void imuDataReady(MsgIMU_t data);
    void ahrsDataReady(MsgAHRS_t data);
    void insgpsDataReady(MsgINSGPS_t data);
    void navFrameReady(NavFrame frame);   // 姿态页只消费这一个（设备无关）

    void rawRxData(const QByteArray &data);   // 原始字节，转发给监控页统计
    void rawTxData(const QByteArray &data);

    void asciiLog(const QString &line);   // 模块的 ASCII 回应，进"模块消息"区
    void cmdAck();                        // 配置命令被确认
    void cmdError();

    void portOpened(bool success, const QString &msg);   // 打开结果（异步回报）
    void portClosed();
    void statusMessage(const QString &msg);

private slots:
    void onDataReceived(qint64 channelId, const QByteArray &data, qint64 timestampMs);
    // 驱动来的原始字节：先喂 HiPNUCLink 解二进制帧，剩下的当 ASCII 行处理
    void onStateChanged(jjcom::core::ConnectionState state, const QString &detail);
    void onHi91(const hi91_t &imu);
    // 解出一帧 0x91：IMU + AHRS 一起算，再交给 m_ins 积分出 INS，最后合成 NavFrame

private:
    void autoStartLog();                       // 打开成功后自动下发 UNLOGALL + LOG HI91 ONTIME 0.01
    void handleAscii(const QByteArray &data);  // 把非二进制残留按行解析，识别 OK / ERR 回应

    jjcom::core::ICommunicationDriver *m_driver = nullptr;   // 借用，不拥有
    HiPNUCLink *m_link = nullptr;        // 二进制解帧器（HI91），父子关系由 this 管理
    HiPNUCInsEstimator m_ins;            // 按值持有：纯计算对象，不需要堆分配

    QByteArray m_asciiBuffer;   // ASCII 回应行缓冲（等 \r\n 拼完整）
    QByteArray m_rawPending;    // 驱动按 20ms 聚合上报，这里攒着再往外发，避免监控页碎成上百条
    QElapsedTimer m_rawTimer;   // 配合 m_rawPending 做聚合节流
    bool m_wasConnected = false;   // 用来识别"从连接变成断开"的边沿，据此发 portClosed
};

#endif // JJCOM_MODULES_ATTITUDE_N200_N200DEVICEWORKER_H
