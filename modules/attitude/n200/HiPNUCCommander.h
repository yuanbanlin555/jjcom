#ifndef HIPNUCCOMMANDER_H
#define HIPNUCCOMMANDER_H

#include <QByteArray>
#include <QString>

/**
 * @brief HiPNUC 配置命令构造器
 *
 * 对应 FDILink 的 FDILinkCommander，但不负责串口：只把「想干什么」拼成
 * 模块能识别的 ASCII 命令（以 \r\n 结尾）。调用方拿到 QByteArray 后直接写串口。
 *
 * 参考《3.HI13指令与编程手册》2.模块配置命令。
 * 注意：改波特率/安装矩阵后需要 saveConfig() + reboot() 才真正生效。
 */
class HiPNUCCommander
{
public:
    // 全 static：这个类没有实例状态，本质是"一组拼字符串的纯函数"，
    // 所以不需要 new 一个 Commander，直接 HiPNUCCommander::logFrame(...) 调即可。

    enum MsgTag {
        MsgHi91 = 0x91,   // 浮点 IMU 帧（姿态页用的就是它）
        MsgHi92 = 0x92    // 整型 IMU 帧（更省带宽，但精度低一些）
    };

    /** 拼一条原始命令，自动补 \r\n */
    /// 所有方法最终都走这里：模块只认以 \r\n 结尾的 ASCII 行。
    static QByteArray make(const QString &command);

    /** LOG <MSG> ONTIME <period>；hz<=0 表示关闭该帧输出 */
    static QByteArray logFrame(int msgTag, int hz);
    /** UNLOGALL：取消全部定时输出 */
    static QByteArray unlogAll();
    /** LOG ENABLE / LOG DISABLE：全局开关 */
    static QByteArray logEnable(bool enable);

    /** LOG VERSION / LOG USRCONFIG / LOG COMCONFIG：查询与握手用 */
    static QByteArray queryVersion();
    static QByteArray queryUserConfig();
    static QByteArray queryComConfig();

    /** SERIALCONFIG <baud>，配合 saveConfig()+reboot() 生效 */
    static QByteArray setBaud(int baud);
    /** SAVECONFIG：保存到 Flash */
    static QByteArray saveConfig();
    /** REBOOT：软复位，等同重新上电 */
    static QByteArray reboot();
    /** FRESET：恢复出厂（连波特率一起恢复，慎用） */
    static QByteArray factoryReset();

    /** CONFIG ATT MODE 0 = 6轴 / 1 = 9轴(AHRS) */
    static QByteArray setAttMode(int mode);
    /** CONFIG ATT RST 3：自动校平，执行时模块必须静止 */
    static QByteArray levelAttitude();
    /** CONFIG YAW <mode> <deg>，mode 0 相对 / 1 绝对 */
    static QByteArray setYaw(int mode, double deg);
    /** CONFIG IMU URFR，按行优先 3x3 传入 */
    static QByteArray setInstallMatrix(const double matrix[9]);
    /** FCAL WB AUTO <seconds>：陀螺零偏自动估算，执行时模块必须静止 */
    static QByteArray gyroBiasAutoCal(int seconds);

    /** 回包判定：模块对配置命令返回 "OK" / "ERR" */
    /// 用于把 ASCII 回包分成三类：OK（成功）、ERR（失败）、其余（普通日志）。
    /// 判断逻辑在 .cpp 里，做的是"去掉空白后前缀比较"，不是精确相等。
    static bool isAck(const QString &line);
    static bool isError(const QString &line);
};

#endif // HIPNUCCOMMANDER_H
