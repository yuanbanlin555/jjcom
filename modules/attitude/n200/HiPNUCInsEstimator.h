#ifndef HIPNUCINSESTIMATOR_H
#define HIPNUCINSESTIMATOR_H

#include "nav_types.h"
#include "hipnuc_dec.h"

/**
 * @brief N200 速度估计器（无 GNSS 情况下的纯惯导）
 *
 * 输入 0x91（加速度 g / 角速度 deg/s / 四元数），输出与 FDI 0x42 同构的
 * MsgINSGPS_t，让上层（里程、BTS 测距、界面）不需要区分设备型号。
 *
 * 处理链：载体系去零偏 -> 转 NED -> 扣重力 -> 积分得速度/位置。
 * 漂移控制：静止检测（角速度小 + 加速度模接近 1g）期间做零速修正（ZUPT），
 * 同时用静止段的残差在线估计加速度计零偏。
 *
 * 注意：纯加速度积分没有绝对参考，长时间运动会累积漂移，这是物理限制，
 * 不是实现问题。静止时 ZUPT 会把误差清掉，因此"走-停-走"场景可用。
 */
class HiPNUCInsEstimator
{
public:
    HiPNUCInsEstimator();

    /** 重新开始积分（重连/切换设备时调用） */
    void reset();

    /** 喂一帧 0x91，返回当帧的速度/位置等 NED 量 */
    MsgINSGPS_t update(const hi91_t &imu);

    /** 当前水平合速度，m/s */
    double horizontalSpeed() const;

    /** 是否处于静止判定（调试/界面可用） */
    bool isStatic() const { return m_isStatic; }

private:
    // 纯计算类，没有 QObject 也没有信号：输入一帧、输出一个结构，调用方自己决定怎么发信号
    bool     m_initialized;   // 第一帧只记时间基准，不积分
    uint32_t m_lastTimeMs;    // 上一帧的模块时间（毫秒），用来算 dt
    double   m_vNed[3];      // NED 速度
    double   m_posNed[3];    // NED 位置（上电为 0）
    double   m_biasBody[3];  // 载体系加速度计零偏估计（静止段在线学出来的）
    double   m_staticTime;   // 静止持续时长（用于判断"稳定静止"再启动 ZUPT）
    bool     m_isStatic;
};

#endif // HIPNUCINSESTIMATOR_H
