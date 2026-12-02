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
    /// 必须调：上一根线的半包残留在状态机里，不清会拿旧数据拼到新数据前面，
    /// 表现就是"重连后前几帧是乱的"。
    void reset();

    /** 喂入一段原始字节，返回本次解析出的完整帧数（可能一次喂入多帧） */
    /// 返回帧数而不是帧列表：帧是通过信号发出去的，返回值只用于调试/统计。
    /// 半包会留在 m_raw 内部，下次 feed 自动续上 —— 这就是"有状态解析"。
    int feed(const QByteArray &bytes);

    /** 累计解出的帧数，用于统计丢包/调试 */
    qint64 frameCount() const { return m_frameCount; }

signals:
    void hi91Ready(const hi91_t &imu);   // 0x91 浮点 IMU 帧 —— 姿态页只处理这一种
    void hi92Ready(const hi92_t &imu);   // 0x92 整型 IMU 帧（本固件配置下不会出现）
    void hi81Ready(const hi81_t &ins);   // 0x81 组合导航帧
    void hi83Ready(const hi83_t &ins);   // 0x83 可选 INS 帧（固件合速度解算）
    void parseError();                   // CRC16 校验失败 —— 通常意味着波特率不对或线接触不良

private:
    quint8 currentTag() const;   // 当前状态机里正在拼的报文类型（0x91/0x92/…）

    hipnuc_raw_t m_raw;   // 官方解码器的状态（含缓冲、长度、校验中间量），按值持有
    qint64 m_frameCount;
};

Q_DECLARE_METATYPE(hi91_t)
Q_DECLARE_METATYPE(hi92_t)
Q_DECLARE_METATYPE(hi81_t)
Q_DECLARE_METATYPE(hi83_t)

#endif // HIPNUCLINK_H
