#ifndef JJCOM_MODULES_SERIAL_SERIALDRIVER_H
#define JJCOM_MODULES_SERIAL_SERIALDRIVER_H

#include <atomic>
#include <mutex>
#include <thread>

#include <QList>
#include <QStringList>
#include <QByteArray>

#include "core/communication/CommunicationDriverBase.h"
#include "core/platform/SerialPortEnumerator.h"

namespace jjcom::modules::serial {

/// Windows 原生串口驱动（基于 Win32 API，不依赖 Qt SerialPort 模块）
/// 线程模型：
///   驱动对象本身活在它被 bindToThread 指定的线程（通常是主线程）；
///   m_reader 是另一条 std::thread，专门跑阻塞 ReadFile；
///   读成功 -> emitDataReceived()（基类里会切回对象线程再发信号）；
///   读失败 -> QMetaObject::invokeMethod 到本对象线程执行 handleReadFailure，
///   所以拔线后的状态更新、句柄释放都在安全线程里做，不会跟读线程打架。
class SerialDriver : public jjcom::core::CommunicationDriverBase {
    Q_OBJECT
public:
    /// 串口条目（定义在 core/platform/SerialPortEnumerator.h，供多个模块共用）
    /// 用 using 起个别名，只是为了本文件里写起来短
    using PortInfo = jjcom::core::SerialPortInfo;
    explicit SerialDriver(QObject *parent = nullptr);
    ~SerialDriver() override;

    QString driverType() const override { return QStringLiteral("serial"); }

    // validateConfiguration 检查端口是否存在、波特率是否在支持列表里；
    // 失败时往 reason 写中文原因，界面直接弹这个
    bool validateConfiguration(const jjcom::core::CommunicationConfig &cfg, QString *reason) const override;
    bool setConfiguration(const jjcom::core::CommunicationConfig &cfg) override;
    jjcom::core::CommunicationConfig configuration() const override { return m_config; }

    QList<qint64> channels() const override { return QList<qint64>{0}; }
    // 串口永远只有一个通道 -> 固定返回 {0}，不像 TCP 服务端会返回多个

    QString channelName(qint64 channelId) const override;   // 只有一个，实现里直接返回端口名

    // 串口下没有可选项，返回空列表即可；界面据此不显示"高级选项"
    QStringList supportedOptions() const override;
    bool setOption(const QString &key, const QVariant &value) override;
    QVariant option(const QString &key) const override;

    /// 枚举系统可用串口（优先 SetupAPI 取友好名，缺失时回退设备名）
    static QList<PortInfo> availablePortInfos();   // static：不依赖实例，页面刷新下拉框时直接调
    /// 仅返回设备名列表（COM1、COM3…）
    static QStringList availablePorts();

protected:
    // 基类的 open/close/sendData 是 final，这里只实现真正的 I/O
    bool doOpen(QString *error) override;      // CreateFile + 配置 DCB + 启读线程
    void doClose() override;                   // 停线程 + 关句柄
    qint64 doWrite(qint64 channelId, const QByteArray &payload) override;   // WriteFile，加锁串行

private slots:
    /// 读线程失败时回到驱动线程执行的收尾：上报错误 + 释放句柄 + 状态翻回未连接
    /// 声明成 slot 是为了能被 invokeMethod(Qt::QueuedConnection) 调用
    void handleReadFailure(quint64 win32Error);

private:
    void readLoop();      // 读线程主循环：ReadFile 阻塞等待，成功就 emitDataReceived
    void releaseHandle(); // 释放底层句柄并等待读线程退出

    void         *m_handle = nullptr;       // Win32 HANDLE（用 void* 而不是 HANDLE 类型，避免头文件里 include windows.h）
    std::thread   m_reader;                 // 接收线程（std::thread，不是 QThread）
    std::atomic_bool m_running{false};      // 读线程运行标志；atomic 因为两条线程都要读写
    std::mutex    m_writeMutex;             // 写操作互斥：用户连点发送时避免 WriteFile 交错
};

} // namespace jjcom::modules::serial

#endif
