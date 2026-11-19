#ifndef JJCOM_CORE_PLATFORM_SERIALPORTENUMERATOR_H
#define JJCOM_CORE_PLATFORM_SERIALPORTENUMERATOR_H

#include <QList>
#include <QString>
#include <QStringList>

namespace jjcom::core {

/// 串口条目：portName 为设备名（COM3），description 为系统友好名（USB-SERIAL CH340 (COM3)）
struct SerialPortInfo {
    QString portName;
    QString description;
};

/**
 * @brief 系统串口枚举（Windows 原生实现，不依赖 Qt SerialPort）
 *
 * 放在 core 层供多个模块共用：串口模块的下拉框、姿态模块的惯导连接页都从这里取列表，
 * 避免模块之间互相 include。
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
