#include "HiPNUCAdapter.h"
#include "hipnuc_common.h"

#include <cmath>
#include <cstring>

namespace {

using HipnucConst::kDeg2Rad;
using HipnucConst::kGravity;

const double kMicroTeslaToMilliGauss = 10.0;        // 1 uT = 10 mG
const double kHalfSqrt2     = 0.7071067811865476;   // 1/sqrt(2)

/* S = [[0,1,0],[1,0,0],[0,0,-1]]，是绕 (1,1,0)/√2 转 180° 的四元数 */
const double kFrameQuat[4] = { 0.0, kHalfSqrt2, kHalfSqrt2, 0.0 };

void quatMultiply(const double a[4], const double b[4], double out[4])
{
    out[0] = a[0] * b[0] - a[1] * b[1] - a[2] * b[2] - a[3] * b[3];
    out[1] = a[0] * b[1] + a[1] * b[0] + a[2] * b[3] - a[3] * b[2];
    out[2] = a[0] * b[2] - a[1] * b[3] + a[2] * b[0] + a[3] * b[1];
    out[3] = a[0] * b[3] + a[1] * b[2] - a[2] * b[1] + a[3] * b[0];
}

void quatToMatrix(const double q[4], double R[3][3])
{
    const double w = q[0], x = q[1], y = q[2], z = q[3];

    R[0][0] = 1.0 - 2.0 * (y * y + z * z);
    R[0][1] = 2.0 * (x * y - w * z);
    R[0][2] = 2.0 * (x * z + w * y);

    R[1][0] = 2.0 * (x * y + w * z);
    R[1][1] = 1.0 - 2.0 * (x * x + z * z);
    R[1][2] = 2.0 * (y * z - w * x);

    R[2][0] = 2.0 * (x * z - w * y);
    R[2][1] = 2.0 * (y * z + w * x);
    R[2][2] = 1.0 - 2.0 * (x * x + y * y);
}

/* ENU/RFU 姿态 -> NED/FRD 姿态：R' = S * R * S（S 自逆） */
void quatFrameToNedFrd(const float srcQuat[4], double out[4])
{
    double q[4] = { srcQuat[0], srcQuat[1], srcQuat[2], srcQuat[3] };
    double tmp[4];

    quatMultiply(kFrameQuat, q, tmp);
    quatMultiply(tmp, kFrameQuat, out);

    if (out[0] < 0.0) {          // 统一取 w >= 0 的等价表示
        out[0] = -out[0];
        out[1] = -out[1];
        out[2] = -out[2];
        out[3] = -out[3];
    }
}

} // namespace

void HiPNUCAdapter::rotationFromQuat(const float quat[4], double R[3][3])
{
    double q[4];
    quatFrameToNedFrd(quat, q);
    quatToMatrix(q, R);
}

void HiPNUCAdapter::bodyRFUtoFRD(const float in[3], float out[3])
{
    out[0] =  in[1];
    out[1] =  in[0];
    out[2] = -in[2];
}

MsgIMU_t HiPNUCAdapter::toMsgIMU(const hi91_t &src)
{
    MsgIMU_t dst;
    std::memset(&dst, 0, sizeof(dst));

    float gyr[3] = { src.gyr[0], src.gyr[1], src.gyr[2] };
    float acc[3] = { src.acc[0], src.acc[1], src.acc[2] };
    float mag[3] = { src.mag[0], src.mag[1], src.mag[2] };
    float tmp[3];

    bodyRFUtoFRD(gyr, tmp);
    dst.gyro_x = static_cast<float>(tmp[0] * kDeg2Rad);
    dst.gyro_y = static_cast<float>(tmp[1] * kDeg2Rad);
    dst.gyro_z = static_cast<float>(tmp[2] * kDeg2Rad);

    bodyRFUtoFRD(acc, tmp);
    dst.accel_x = static_cast<float>(tmp[0] * kGravity);
    dst.accel_y = static_cast<float>(tmp[1] * kGravity);
    dst.accel_z = static_cast<float>(tmp[2] * kGravity);

    bodyRFUtoFRD(mag, tmp);
    dst.mag_x = static_cast<float>(tmp[0] * kMicroTeslaToMilliGauss);
    dst.mag_y = static_cast<float>(tmp[1] * kMicroTeslaToMilliGauss);
    dst.mag_z = static_cast<float>(tmp[2] * kMicroTeslaToMilliGauss);

    dst.imu_temperature = static_cast<float>(src.temp);
    dst.pressure = src.air_pressure;
    dst.pressure_temperature = 0.0f;                     // 0x91 无此字段

    dst.timestamp = static_cast<int64_t>(src.system_time) * 1000;  // ms -> us（模块开机计时）

    return dst;
}

MsgAHRS_t HiPNUCAdapter::toMsgAHRS(const hi91_t &src)
{
    MsgAHRS_t dst;
    std::memset(&dst, 0, sizeof(dst));

    double q[4];
    quatFrameToNedFrd(src.quat, q);

    dst.Q1 = static_cast<float>(q[0]);
    dst.Q2 = static_cast<float>(q[1]);
    dst.Q3 = static_cast<float>(q[2]);
    dst.Q4 = static_cast<float>(q[3]);

    double R[3][3];
    quatToMatrix(q, R);

    double roll = 0.0, pitch = 0.0, yaw = 0.0;
    matrixToEulerZYX(R, roll, pitch, yaw);

    dst.roll    = static_cast<float>(roll);
    dst.pitch   = static_cast<float>(pitch);
    dst.heading = static_cast<float>(yaw);

    dst.rollSpeed    = 0.0f;    // 0x91 不输出角速度，需由上层差分或改用 gyr
    dst.pitchSpeed   = 0.0f;
    dst.headingSpeed = 0.0f;

    return dst;
}

void HiPNUCAdapter::matrixToEulerZYX(const double R[3][3], double &roll, double &pitch, double &yaw)
{
    const double sinPitch = -R[2][0];

    pitch = std::asin(sinPitch > 1.0 ? 1.0 : (sinPitch < -1.0 ? -1.0 : sinPitch));
    roll  = std::atan2(R[2][1], R[2][2]);
    yaw   = std::atan2(R[1][0], R[0][0]);
}
