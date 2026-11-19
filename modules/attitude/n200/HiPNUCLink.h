#ifndef HIPNUCLINK_H
#define HIPNUCLINK_H

#include <QObject>
#include <QByteArray>

#include "hipnuc_dec.h"

/**
 * @brief HiPNUC 协议串口接收门面
 *
 * 只做「字节流 -> 官方结构体」的事：内部维护官方解码状态机，处理粘包/半包，
 * 解出一帧就发对应信号。单位换算、坐标系变换（RFU->FRD、ENU->NED）不在本类，
 * 由上层适配层处理。
 */
class HiPNUCLink : public QObject
{
    Q_OBJECT
public:
    explicit HiPNUCLink(QObject *parent = nullptr);

    /** 清空解码状态机，串口重连时调用 */
    void reset();

    /** 喂入一段原始字节，返回本次解析出的完整帧数（可能一次喂入多帧） */
    int feed(const QByteArray &bytes);

    /** 累计解出的帧数，用于统计丢包/调试 */
    qint64 frameCount() const { return m_frameCount; }

signals:
    void hi91Ready(const hi91_t &imu);   // 0x91 浮点 IMU 帧
    void hi92Ready(const hi92_t &imu);   // 0x92 整型 IMU 帧
    void hi81Ready(const hi81_t &ins);   // 0x81 组合导航帧
    void hi83Ready(const hi83_t &ins);   // 0x83 可选 INS 帧（固件合速度解算）
    void parseError();                   // CRC16 校验失败

private:
    quint8 currentTag() const;

    hipnuc_raw_t m_raw;
    qint64 m_frameCount;
};

Q_DECLARE_METATYPE(hi91_t)
Q_DECLARE_METATYPE(hi92_t)
Q_DECLARE_METATYPE(hi81_t)
Q_DECLARE_METATYPE(hi83_t)

#endif // HIPNUCLINK_H
