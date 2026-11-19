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
class SerialDriver : public jjcom::core::CommunicationDriverBase {
    Q_OBJECT
public:
    /// 串口条目（定义在 core/platform/SerialPortEnumerator.h，供多个模块共用）
    using PortInfo = jjcom::core::SerialPortInfo;
    explicit SerialDriver(QObject *parent = nullptr);
    ~SerialDriver() override;

    QString driverType() const override { return QStringLiteral("serial"); }

    bool validateConfiguration(const jjcom::core::CommunicationConfig &cfg, QString *reason) const override;
    bool setConfiguration(const jjcom::core::CommunicationConfig &cfg) override;
    jjcom::core::CommunicationConfig configuration() const override { return m_config; }

    QList<qint64> channels() const override { return QList<qint64>{0}; }
    QString channelName(qint64 channelId) const override;

    QStringList supportedOptions() const override;
    bool setOption(const QString &key, const QVariant &value) override;
    QVariant option(const QString &key) const override;

    /// 枚举系统可用串口（优先 SetupAPI 取友好名，缺失时回退设备名）
    static QList<PortInfo> availablePortInfos();
    /// 仅返回设备名列表（COM1、COM3…）
    static QStringList availablePorts();

protected:
    bool doOpen(QString *error) override;
    void doClose() override;
    qint64 doWrite(qint64 channelId, const QByteArray &payload) override;

private slots:
    /// 读线程失败时回到驱动线程执行的收尾：上报错误 + 释放句柄 + 状态翻回未连接
    void handleReadFailure(quint64 win32Error);

private:
    void readLoop();      // 读线程主循环
    void releaseHandle(); // 释放底层句柄并等待读线程退出

    void         *m_handle = nullptr;          // Win32 HANDLE
    std::thread   m_reader;                    // 接收线程
    std::atomic_bool m_running{false};         // 读线程运行标志
    std::mutex    m_writeMutex;                // 写操作互斥
};

} // namespace jjcom::modules::serial

#endif
