#ifndef JJCOM_MODULES_ATTITUDE_N200_NAV_TYPES_H
#define JJCOM_MODULES_ATTITUDE_N200_NAV_TYPES_H

#include <cstdint>

#include <QMetaType>

/**
 * @brief N200Pro 驱动对外输出的公共数据结构
 *
 * 说明：原 N200pro 工程依赖 ../common/nav_types.h，但拖入 jjcom 的目录里只带了
 * 驱动源码、缺少 common 与 api 目录。这里按驱动内部的实际使用点（HiPNUCAdapter、
 * HiPNUCInsEstimator、N200DeviceWorker）重建了所需字段，字段名与单位保持原义：
 *   - 角速度 rad/s、加速度 m/s²（含重力）、磁场 mG
 *   - 欧拉角为弧度，航向 0 指向北（NED）
 *   - timestamp 单位微秒（模块开机计时）
 *
 * 若后续拿到原始 common/nav_types.h 且字段更全，替换本文件即可；驱动只用到这里
 * 定义的这些字段。
 */

/// 单帧 IMU 数据（0x91 换轴换单位后的结果）
struct MsgIMU_t {
    int64_t timestamp = 0;              ///< 微秒，模块开机计时
    float   gyro_x = 0.0f;              ///< rad/s
    float   gyro_y = 0.0f;
    float   gyro_z = 0.0f;
    float   accel_x = 0.0f;             ///< m/s²，含重力
    float   accel_y = 0.0f;
    float   accel_z = 0.0f;
    float   mag_x = 0.0f;               ///< mG
    float   mag_y = 0.0f;
    float   mag_z = 0.0f;
    float   imu_temperature = 0.0f;     ///< ℃
    float   pressure = 0.0f;            ///< Pa
    float   pressure_temperature = 0.0f;
};

/// 姿态数据（欧拉角为弧度，ZYX 顺序）
struct MsgAHRS_t {
    float Q1 = 1.0f;                    ///< w
    float Q2 = 0.0f;                    ///< x
    float Q3 = 0.0f;                    ///< y
    float Q4 = 0.0f;                    ///< z
    float roll = 0.0f;                  ///< rad
    float pitch = 0.0f;                 ///< rad
    float heading = 0.0f;               ///< rad，0 为正北
    float rollSpeed = 0.0f;             ///< rad/s（0x91 无角速度，置 0）
    float pitchSpeed = 0.0f;
    float headingSpeed = 0.0f;
};

/// 纯惯导积分结果（与 FDI 0x42 同构）
struct MsgINSGPS_t {
    int64_t timestamp = 0;              ///< 微秒
    float   velocity_north = 0.0f;      ///< m/s
    float   velocity_east = 0.0f;
    float   velocity_down = 0.0f;
    float   body_vel_x = 0.0f;
    float   body_vel_y = 0.0f;
    float   body_vel_z = 0.0f;
    float   acceleration_north = 0.0f;  ///< m/s²
    float   acceleration_east = 0.0f;
    float   acceleration_down = 0.0f;
    float   body_accel_x = 0.0f;
    float   body_accel_y = 0.0f;
    float   body_accel_z = 0.0f;
    float   location_north = 0.0f;      ///< m，上电为 0
    float   location_east = 0.0f;
    float   location_down = 0.0f;
    float   pressure_altitude = 0.0f;   ///< m
};

/// 设备无关的统一快照：其他模块只认这一个结构即可
struct NavFrame {
    int64_t timestamp_us = 0;
    int     device_type = 0;            ///< 1 = N200Pro
    int     gps_valid = 0;              ///< N200Pro 物理无 GPS，恒 0
    int     gps_fix_status = 0;
    double  lat_rad = 0.0;
    double  lon_rad = 0.0;

    float   gyro[3] = {0.0f, 0.0f, 0.0f};   ///< rad/s
    float   accel[3] = {0.0f, 0.0f, 0.0f};  ///< m/s²
    float   mag[3] = {0.0f, 0.0f, 0.0f};     ///< mG
    float   temperature_c = 0.0f;
    float   pressure_pa = 0.0f;

    float   roll = 0.0f;                ///< rad
    float   pitch = 0.0f;               ///< rad
    float   heading = 0.0f;             ///< rad
    float   quat[4] = {1.0f, 0.0f, 0.0f, 0.0f};

    float   vel_ned[3] = {0.0f, 0.0f, 0.0f};
    float   body_vel[3] = {0.0f, 0.0f, 0.0f};
    float   accel_ned[3] = {0.0f, 0.0f, 0.0f};
    float   body_accel[3] = {0.0f, 0.0f, 0.0f};
    float   pos_ned[3] = {0.0f, 0.0f, 0.0f};
    float   pressure_alt_m = 0.0f;
};

Q_DECLARE_METATYPE(MsgIMU_t)
Q_DECLARE_METATYPE(MsgAHRS_t)
Q_DECLARE_METATYPE(MsgINSGPS_t)
Q_DECLARE_METATYPE(NavFrame)

#endif // JJCOM_MODULES_ATTITUDE_N200_NAV_TYPES_H
