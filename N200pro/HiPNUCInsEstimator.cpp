#include "HiPNUCInsEstimator.h"
#include "HiPNUCAdapter.h"
#include "hipnuc_common.h"

#include <cmath>
#include <cstring>

namespace {

using HipnucConst::kDeg2Rad;
using HipnucConst::kGravity;

/* 静止判据：角速度全部轴小于 0.8deg/s 且加速度模与 1g 相差小于 0.2m/s^2。
 * 阈值偏严是故意的：纯 IMU 无法区分"真静止"与"极平稳的直线加速"，
 * 宁可漏判（少做一次零速修正）也不要误判（把真实运动清零）。 */
const double kStaticGyroMax = 0.8 * kDeg2Rad;
const double kStaticAccTol  = 0.20;
const double kStaticHold    = 0.5;      // 持续 0.5s 才认定为静止

const double kAccLimit      = 5.0 * kGravity;   // 单轴加速度限幅，挡脉冲毛刺
const double kBiasAlpha     = 0.02;             // 零偏估计 EMA 系数

inline double norm3(const double v[3])
{
    return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}

inline double clampAbs(double v, double limit)
{
    if (v >  limit) return  limit;
    if (v < -limit) return -limit;
    return v;
}

} // namespace

HiPNUCInsEstimator::HiPNUCInsEstimator()
{
    reset();
}

void HiPNUCInsEstimator::reset()
{
    m_initialized = false;
    m_lastTimeMs  = 0;
    m_staticTime  = 0.0;
    m_isStatic    = false;

    for (int i = 0; i < 3; ++i)
    {
        m_vNed[i]     = 0.0;
        m_posNed[i]   = 0.0;
        m_biasBody[i] = 0.0;
    }
}

double HiPNUCInsEstimator::horizontalSpeed() const
{
    return std::sqrt(m_vNed[0] * m_vNed[0] + m_vNed[1] * m_vNed[1]);
}

MsgINSGPS_t HiPNUCInsEstimator::update(const hi91_t &imu)
{
    MsgINSGPS_t msg;
    std::memset(&msg, 0, sizeof(msg));

    msg.timestamp = static_cast<int64_t>(imu.system_time) * 1000;  // ms -> us

    // ---- 1. 姿态：RFU/ENU 四元数 -> FRD/NED 旋转矩阵 ----
    double R[3][3];
    HiPNUCAdapter::rotationFromQuat(imu.quat, R);

    // ---- 2. 载体系量换轴、换算单位 ----
    float gyrRaw[3] = { imu.gyr[0], imu.gyr[1], imu.gyr[2] };
    float accRaw[3] = { imu.acc[0], imu.acc[1], imu.acc[2] };
    float gyrBody[3];
    float accBody[3];
    HiPNUCAdapter::bodyRFUtoFRD(gyrRaw, gyrBody);
    HiPNUCAdapter::bodyRFUtoFRD(accRaw, accBody);

    double gyr[3];
    double acc[3];
    for (int i = 0; i < 3; ++i)
    {
        gyr[i] = gyrBody[i] * kDeg2Rad;
        acc[i] = accBody[i] * kGravity;
    }

    const double accNorm = norm3(acc);

    // 原始载体系加速度先写进报文，便于界面看传感器本身的值
    msg.body_accel_x = static_cast<float>(acc[0]);
    msg.body_accel_y = static_cast<float>(acc[1]);
    msg.body_accel_z = static_cast<float>(acc[2]);

    // ---- 3. 首帧只做初始化 ----
    if (!m_initialized)
    {
        m_initialized = true;
        m_lastTimeMs  = imu.system_time;
        msg.acceleration_down = static_cast<float>(kGravity);
        return msg;
    }

    // ---- 4. 帧间隔：用模块时间戳，整型化避免浮点累计误差 ----
    const int32_t deltaMs = static_cast<int32_t>(imu.system_time - m_lastTimeMs);
    double dt = 0.0;
    if (deltaMs > 0 && deltaMs < 500)       // 正常 10ms；>500ms 视为断流，不积分
        dt = static_cast<double>(deltaMs) / 1000.0;
    m_lastTimeMs = imu.system_time;

    // ---- 5. 静止判定与零偏估计 ----
    const bool gyroStill = norm3(gyr) < kStaticGyroMax;
    const bool accStill  = std::fabs(accNorm - kGravity) < kStaticAccTol;

    if (dt > 0.0)
    {
        if (gyroStill && accStill)
            m_staticTime += dt;
        else
            m_staticTime = 0.0;
    }
    m_isStatic = (m_staticTime > kStaticHold);

    if (m_isStatic)
    {
        // 静止时理论加速度 = -g * R 的第三行（重力在载体系中的投影），
        // 残差即零偏，用 EMA 慢慢学；宁可慢也不要被一次抖动带偏
        for (int i = 0; i < 3; ++i)
        {
            const double expect = -kGravity * R[2][i];
            const double residual = acc[i] - expect;
            m_biasBody[i] += kBiasAlpha * (residual - m_biasBody[i]);
        }
    }

    // ---- 6. 去零偏 -> 转 NED -> 扣重力 ----
    double aNed[3];
    const double c0 = clampAbs(acc[0] - m_biasBody[0], kAccLimit);
    const double c1 = clampAbs(acc[1] - m_biasBody[1], kAccLimit);
    const double c2 = clampAbs(acc[2] - m_biasBody[2], kAccLimit);
    for (int i = 0; i < 3; ++i)
        aNed[i] = R[i][0] * c0 + R[i][1] * c1 + R[i][2] * c2;
    aNed[2] += kGravity;   // NED 中重力沿 +D，加速度计测得的是比力，需加回重力

    // ---- 7. 积分：静止则零速修正，否则梯形积分推进位置 ----
    if (m_isStatic)
    {
        m_vNed[0] = m_vNed[1] = m_vNed[2] = 0.0;
    }
    else if (dt > 0.0)
    {
        for (int i = 0; i < 3; ++i)
        {
            const double vPrev = m_vNed[i];
            m_vNed[i] += aNed[i] * dt;
            m_posNed[i] += 0.5 * (vPrev + m_vNed[i]) * dt;
        }
    }

    // ---- 8. 填充报文 ----
    msg.velocity_north = static_cast<float>(m_vNed[0]);
    msg.velocity_east  = static_cast<float>(m_vNed[1]);
    msg.velocity_down  = static_cast<float>(m_vNed[2]);

    msg.acceleration_north = static_cast<float>(aNed[0]);
    msg.acceleration_east  = static_cast<float>(aNed[1]);
    msg.acceleration_down  = static_cast<float>(aNed[2]);

    msg.location_north = static_cast<float>(m_posNed[0]);
    msg.location_east  = static_cast<float>(m_posNed[1]);
    msg.location_down  = static_cast<float>(m_posNed[2]);

    // 载体系速度 = R^T * v_ned
    msg.body_vel_x = static_cast<float>(R[0][0] * m_vNed[0] + R[1][0] * m_vNed[1] + R[2][0] * m_vNed[2]);
    msg.body_vel_y = static_cast<float>(R[0][1] * m_vNed[0] + R[1][1] * m_vNed[1] + R[2][1] * m_vNed[2]);
    msg.body_vel_z = static_cast<float>(R[0][2] * m_vNed[0] + R[1][2] * m_vNed[1] + R[2][2] * m_vNed[2]);

    return msg;
}
