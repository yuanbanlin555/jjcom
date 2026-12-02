#ifndef JJCOM_CORE_PLATFORM_SERIALPORTENUMERATOR_H
#define JJCOM_CORE_PLATFORM_SERIALPORTENUMERATOR_H

#include <QList>
#include <QString>
#include <QStringList>

namespace jjcom::core {

/// 串口条目：portName 为设备名（COM3），description 为系统友好名（USB-SERIAL CH340 (COM3)）
/// 两者一一对应：下拉框显示 description，真正打开端口用 portName。
/// 这就是 QML 里为什么到处要 ports.indexOf(...) 反查 —— 显示的和用的是两套字符串。
struct SerialPortInfo {
    QString portName;      // "COM5"：给 CreateFile 用的设备名
    QString description;   // "USB-Enhanced-SERIAL CH9102 (COM5)"：给用户看的
};

/**
 * @brief 系统串口枚举（Windows 原生实现，不依赖 Qt SerialPort）
 *
 * 放在 core 层供多个模块共用：串口模块的下拉框、姿态模块的惯导连接页都从这里取列表，
 * 避免模块之间互相 include。
 *
 * 为什么不用 Qt SerialPort：本机 Qt 6.8.3 安装没带 SerialPort 模块
 * （CMake 里 Qt6SerialPort_DIR-NOTFOUND），而且拷一份运行库到嵌入式板子上更麻烦。
 * 这里改用 Windows SetupAPI（CMakeLists 里链 setupapi）直接查注册表里的串口设备，
 * 好处是能拿到"友好名"（CH340/CH9102 这种），Qt 的 portName 只有 COMx。
 * 代价是这个文件只能在 Windows 上编译，Linux 版需要另写 /dev/tty* 的枚举。
 */
class SerialPortEnumerator
{
public:
    /// 枚举当前存在的串口，按端口号升序；description 缺省时与 portName 相同
    static QList<SerialPortInfo> availablePorts();
    /// 仅返回设备名（COM1、COM3…）
    static QStringList portNames();
};

} // namespace jjcom::core

#endif // JJCOM_CORE_PLATFORM_SERIALPORTENUMERATOR_H
