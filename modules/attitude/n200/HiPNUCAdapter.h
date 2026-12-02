#ifndef HIPNUCADAPTER_H
#define HIPNUCADAPTER_H

#include "nav_types.h"
#include "hipnuc_dec.h"

/**
 * @brief HiPNUC -> 项目内部结构的适配层
 *
 * 只做两件 FDI 那边不需要的事：
 *   1) 单位换算：acc[G] -> m/s^2、gyr[deg/s] -> rad/s、mag[uT] -> mG
 *   2) 坐标系换算：N200 是 RFU 载体系 + ENU 地理系，项目沿用 FRD + NED
 *
 * 姿态统一走四元数：先把 q 转到 FRD/NED 下的等效四元数，再由旋转矩阵取欧拉角，
 * 不直接对 N200 的 roll/pitch/yaw 换轴（它的欧拉角是 312 顺序，FDI 按 ZYX）。
 */
class HiPNUCAdapter
{
public:
    // 全 static 的纯换算工具：不持有状态，也不发信号，
    // 想让结果出去得由调用方（N200DeviceWorker）自己 emit。
    // 为什么单独拆出来：这套换算在 FDI 那边已经有正确实现，保留独立文件方便对照核对。

    /** 0x91 -> MsgIMU_t（加速度计含重力，与 FDI 0x40 语义一致） */
    static MsgIMU_t toMsgIMU(const hi91_t &src);

    /** 0x91 -> MsgAHRS_t；无角速度和融合姿态，rollSpeed 等置 0 */
    /// 注意：0x91 里没有融合好的欧拉角速率，所以这三个字段只能填 0 ——
    /// 界面上如果要用角速度，请取 gyroX/Y/Z，而不是 rollSpeed。
    static MsgAHRS_t toMsgAHRS(const hi91_t &src);

    /** RFU(右-前-上) -> FRD(前-右-下)：x'=y, y'=x, z'=-z */
    /// 只换轴不缩放：三个分量是重新排列 + 其中一个取反。
    static void bodyRFUtoFRD(const float in[3], float out[3]);

    /** 四元数(w,x,y,z，RFU/ENU) -> FRD/NED 旋转矩阵（速度估计器复用） */
    /// 内部会把四元数本身先转成 FRD/NED 下的等效四元数，再展开成矩阵，
    /// 所以拿到的 R 直接就是"项目坐标系"下的，不用调用方再换轴。
    static void rotationFromQuat(const float quat[4], double R[3][3]);

    /** 欧拉角解算（ZYX：yaw 绕 Z、pitch 绕 Y、roll 绕 X），弧度 */
    /// ZYX 顺序必须一致：换顺序算出来的 pitch/roll 会在某些姿态下差 180°，
    /// 表现为"抬头显示成低头"。
    static void matrixToEulerZYX(const double R[3][3], double &roll, double &pitch, double &yaw);
};

#endif // HIPNUCADAPTER_H
