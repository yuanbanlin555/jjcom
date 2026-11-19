#ifndef HIPNUC_COMMON_H
#define HIPNUC_COMMON_H

/**
 * @brief HiPNUC 模块共享物理常量
 *
 * Adapter / Estimator / 将来可能的其他组件都从这里拿 kGravity / kDegToRad，
 * 避免各自定义导致数值不一致（之前 Adapter 用 M_PI/180，Estimator 写死 0.0174532925199433）。
 *
 * hipnuc_dec.c 是 HiPNUC 官方 C 文件，它自己有 GRAVITY=9.8 和 D2R=0.01745...，不动它。
 */

namespace HipnucConst
{
    constexpr double kGravity  = 9.80665;                       ///< 标准重力加速度 m/s²
    constexpr double kDeg2Rad  = 3.14159265358979323846 / 180.0; ///< 角度→弧度
    constexpr double kRad2Deg  = 180.0 / 3.14159265358979323846; ///< 弧度→角度
}

#endif // HIPNUC_COMMON_H
