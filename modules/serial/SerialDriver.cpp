#include "modules/serial/SerialDriver.h"

#include "core/logger/Logger.h"
#include "core/platform/SerialPortEnumerator.h"

#include <QDateTime>
#include <QMetaObject>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace jjcom::modules::serial {

SerialDriver::SerialDriver(QObject *parent)
    : jjcom::core::CommunicationDriverBase(parent)
{
}

SerialDriver::~SerialDriver()
{
    releaseHandle();
}

QString SerialDriver::channelName(qint64 channelId) const
{
    Q_UNUSED(channelId);
    return m_config.params.value(QStringLiteral("portName")).toString();
}

QStringList SerialDriver::supportedOptions() const
{
    return {QStringLiteral("portName"), QStringLiteral("baudRate"),
            QStringLiteral("dataBits"), QStringLiteral("parity"),
            QStringLiteral("stopBits"), QStringLiteral("flowControl")};
}

bool SerialDriver::setOption(const QString &key, const QVariant &value)
{
    m_config.params.insert(key, value);
    return true;
}

QVariant SerialDriver::option(const QString &key) const
{
    return m_config.params.value(key);
}

QList<SerialDriver::PortInfo> SerialDriver::availablePortInfos()
{
    // 具体枚举实现已下沉到 core/platform/SerialPortEnumerator，姿态模块等复用同一份
    return jjcom::core::SerialPortEnumerator::availablePorts();
}

void SerialDriver::handleReadFailure(quint64 win32Error)
{
    reportError(1001, QStringLiteral("读取串口数据失败"),
                QStringLiteral("error=%1").arg(win32Error));

    if (m_state != jjcom::core::ConnectionState::Connected)
        return;

    // 设备已被移除（USB 拔出/驱动卸载）：释放句柄并回到未连接，避免界面停留在"已连接"。
    // 读线程已在退出流程中，releaseHandle() 的 join 会立即返回。
    releaseHandle();
    setState(jjcom::core::ConnectionState::Disconnected,
             QStringLiteral("串口连接已断开（设备可能已被拔出）"));
}

QStringList SerialDriver::availablePorts()
{
    return jjcom::core::SerialPortEnumerator::portNames();
}

bool SerialDriver::validateConfiguration(const jjcom::core::CommunicationConfig &cfg, QString *reason) const
{
    const QString portName = cfg.params.value(QStringLiteral("portName")).toString();
    if (portName.isEmpty()) {
        if (reason)
            *reason = QStringLiteral("请选择串口");
        return false;
    }
    if (cfg.params.value(QStringLiteral("baudRate"), 0).toInt() <= 0) {
        if (reason)
            *reason = QStringLiteral("波特率无效");
        return false;
    }
    return true;
}

bool SerialDriver::setConfiguration(const jjcom::core::CommunicationConfig &cfg)
{
    if (isConnected())
        return false;
    m_config = cfg;
    return true;
}

bool SerialDriver::doOpen(QString *error)
{
    const QString portName = m_config.params.value(QStringLiteral("portName")).toString();
    if (portName.isEmpty()) {
        if (error)
            *error = QStringLiteral("未指定串口号");
        return false;
    }

    // 串口设备路径必须带 \\\\.\\ 前缀
    const QString devicePath = QStringLiteral("\\\\.\\") + portName;
    HANDLE handle = ::CreateFileW(reinterpret_cast<LPCWSTR>(devicePath.utf16()),
                                  GENERIC_READ | GENERIC_WRITE,
                                  0, nullptr, OPEN_EXISTING, 0, nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
        const DWORD code = ::GetLastError();
        if (error) {
            if (code == ERROR_ACCESS_DENIED)
                *error = QStringLiteral("%1 已被其它程序占用").arg(portName);
            else if (code == ERROR_FILE_NOT_FOUND)
                *error = QStringLiteral("%1 不存在，请确认设备已连接").arg(portName);
            else
                *error = QStringLiteral("打开 %1 失败（错误码 %2）").arg(portName).arg(code);
        }
        return false;
    }

    ::SetupComm(handle, 8192, 8192);

    DCB dcb;
    ::ZeroMemory(&dcb, sizeof(dcb));
    dcb.DCBlength = sizeof(dcb);
    if (!::GetCommState(handle, &dcb)) {
        if (error)
            *error = QStringLiteral("读取串口参数失败（错误码 %1）").arg(::GetLastError());
        ::CloseHandle(handle);
        return false;
    }

    dcb.BaudRate = static_cast<DWORD>(m_config.params.value(QStringLiteral("baudRate"), 115200).toInt());
    dcb.ByteSize = static_cast<BYTE>(m_config.params.value(QStringLiteral("dataBits"), 8).toInt());
    dcb.fBinary = TRUE;

    const QString parity = m_config.params.value(QStringLiteral("parity"), QStringLiteral("None")).toString();
    if (parity == QLatin1String("Odd"))
        dcb.Parity = ODDPARITY;
    else if (parity == QLatin1String("Even"))
        dcb.Parity = EVENPARITY;
    else
        dcb.Parity = NOPARITY;
    dcb.fParity = (dcb.Parity != NOPARITY) ? TRUE : FALSE;

    const QString stopBits = m_config.params.value(QStringLiteral("stopBits"), QStringLiteral("1")).toString();
    if (stopBits == QLatin1String("1.5"))
        dcb.StopBits = ONE5STOPBITS;
    else if (stopBits == QLatin1String("2"))
        dcb.StopBits = TWOSTOPBITS;
    else
        dcb.StopBits = ONESTOPBIT;

    const QString flow = m_config.params.value(QStringLiteral("flowControl"), QStringLiteral("None")).toString();
    if (flow == QLatin1String("Hardware")) {
        dcb.fOutxCtsFlow = TRUE;
        dcb.fRtsControl = RTS_CONTROL_HANDSHAKE;
        dcb.fOutX = FALSE;
        dcb.fInX = FALSE;
    } else if (flow == QLatin1String("Software")) {
        dcb.fOutxCtsFlow = FALSE;
        dcb.fRtsControl = RTS_CONTROL_ENABLE;
        dcb.fOutX = TRUE;
        dcb.fInX = TRUE;
        dcb.XonChar = 0x11;
        dcb.XoffChar = 0x13;
    } else {
        dcb.fOutxCtsFlow = FALSE;
        dcb.fRtsControl = RTS_CONTROL_ENABLE;
        dcb.fOutX = FALSE;
        dcb.fInX = FALSE;
    }

    if (!::SetCommState(handle, &dcb)) {
        if (error)
            *error = QStringLiteral("设置串口参数失败（错误码 %1）").arg(::GetLastError());
        ::CloseHandle(handle);
        return false;
    }

    // 读超时：1ms 内无新字节即返回，能把同一帧字节尽量一次收齐；
    // 空闲时最多等 10ms 返回，保证读线程能及时响应关闭请求
    COMMTIMEOUTS timeouts;
    ::ZeroMemory(&timeouts, sizeof(timeouts));
    timeouts.ReadIntervalTimeout = 5;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    timeouts.ReadTotalTimeoutConstant = 10;
    timeouts.WriteTotalTimeoutMultiplier = 0;
    timeouts.WriteTotalTimeoutConstant = 500;
    ::SetCommTimeouts(handle, &timeouts);
    ::PurgeComm(handle, PURGE_RXCLEAR | PURGE_TXCLEAR);

    m_handle = handle;
    m_running.store(true);
    m_reader = std::thread(&SerialDriver::readLoop, this);

    setState(jjcom::core::ConnectionState::Connected,
             QStringLiteral("%1 已打开").arg(portName));
    jjcom::core::Logger::instance().info(QStringLiteral("serial"),
                                         QStringLiteral("打开串口 %1 @ %2")
                                             .arg(portName)
                                             .arg(dcb.BaudRate));
    return true;
}

void SerialDriver::doClose()
{
    const QString portName = m_config.params.value(QStringLiteral("portName")).toString();
    releaseHandle();
    jjcom::core::Logger::instance().info(QStringLiteral("serial"),
                                         QStringLiteral("关闭串口 %1").arg(portName));
}

void SerialDriver::releaseHandle()
{
    m_running.store(false);
    if (m_reader.joinable())
        m_reader.join();
    if (m_handle) {
        ::PurgeComm(static_cast<HANDLE>(m_handle), PURGE_RXCLEAR | PURGE_TXCLEAR);
        ::CloseHandle(static_cast<HANDLE>(m_handle));
        m_handle = nullptr;
    }
}

void SerialDriver::readLoop()
{
    HANDLE handle = static_cast<HANDLE>(m_handle);
    char buffer[4096];

    // 聚合窗口：同一窗口内的碎片合并成一次上报，避免界面被碎片事件淹没
    static constexpr qint64 kAggregateMs = 20;   // 最长聚合 20ms
    static constexpr int    kMaxBatch    = 4096; // 单次上报字节上限

    QByteArray pending;
    qint64 windowStart = QDateTime::currentMSecsSinceEpoch();

    // 跨线程上报统一排队到驱动所属线程
    auto postChunk = [this](const QByteArray &chunk) {
        QMetaObject::invokeMethod(this, [this, chunk]() {
            emitDataReceived(0, chunk, QDateTime::currentMSecsSinceEpoch());
        }, Qt::QueuedConnection);
    };

    while (m_running.load()) {
        DWORD readBytes = 0;
        if (!::ReadFile(handle, buffer, sizeof(buffer), &readBytes, nullptr)) {
            const DWORD code = ::GetLastError();
            if (m_running.load()) {
                // 回到驱动所属线程再上报：先报错，再释放句柄并把状态翻回"未连接"。
                // USB 转串口被拔出时 ReadFile 会失败，若只报错不改状态，界面会一直停在"已连接"。
                QMetaObject::invokeMethod(this, [this, code]() {
                    handleReadFailure(code);
                }, Qt::QueuedConnection);
            }
            break;
        }

        if (readBytes > 0) {
            if (pending.isEmpty())
                windowStart = QDateTime::currentMSecsSinceEpoch();
            pending.append(buffer, static_cast<int>(readBytes));
        }

        // 窗口到期或达到上限就整批上报，空闲时也会因 ReadFile 超时走到这里
        if (!pending.isEmpty()) {
            const qint64 now = QDateTime::currentMSecsSinceEpoch();
            if (pending.size() >= kMaxBatch || now - windowStart >= kAggregateMs) {
                postChunk(pending);
                pending.clear();
            }
        }
    }

    // 关闭前把残留字节补发出去，避免丢最后一帧
    if (!pending.isEmpty())
        postChunk(pending);
}

qint64 SerialDriver::doWrite(qint64 channelId, const QByteArray &payload)
{
    Q_UNUSED(channelId);
    if (!m_handle)
        return -1;

    std::lock_guard<std::mutex> locker(m_writeMutex);
    DWORD written = 0;
    if (!::WriteFile(static_cast<HANDLE>(m_handle), payload.constData(),
                     static_cast<DWORD>(payload.size()), &written, nullptr))
        return -1;
    return static_cast<qint64>(written);
}

} // namespace jjcom::modules::serial
