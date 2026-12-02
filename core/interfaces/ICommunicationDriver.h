#ifndef JJCOM_CORE_ICOMMUNICATIONDRIVER_H
#define JJCOM_CORE_ICOMMUNICATIONDRIVER_H

#include <QObject>
#include <QByteArray>
#include <QString>
#include <QVariantMap>
#include <QList>

class QThread;

namespace jjcom::core {

/// 连接状态机。所有驱动必须按这个顺序对外报状态：
/// Disconnected -> Connecting -> Connected -> Disconnecting -> Disconnected
/// 出错则进 Error（拔出线、对端关连接），UI 上的"已连接"徽标就是照它显示。
enum class ConnectionState {
    Disconnected,
    Connecting,
    Connected,
    Disconnecting,
    Error
};

struct CommunicationConfig {
    QString     driverType;   // "serial" / "tcp_client" / "tcp_server" / "udp"
    QVariantMap params;       // 驱动私有参数，如 {portName:"COM5", baudRate:921600}
                              // 用 QVariantMap 而不是强类型结构：四种驱动参数差异太大，
                              // 各自 validateConfiguration() 里再做校验
};

struct CommunicationError {
    int     code = 0;         // 对应 core/error_codes.h
    QString message;          // 面向用户的中文提示（直接显示在弹窗里）
    QString detail;           // 原始错误信息（只进日志）
    QString source;           // 哪个驱动报的
};

/// 通信驱动抽象接口。四种通信方式（串口/TCP客户端/TCP服务端/UDP）都实现它，
/// 上层 ViewModel 只跟这个接口打交道，换通信方式不用改 ViewModel 逻辑。
///
/// 关键概念 channelId（通道号）：
///   串口、UDP、TCP客户端 —— 永远只有一个通道，channelId 固定为 0；
///   TCP 服务端 —— 每个接入的客户端占一个 channelId，所以它会有多个通道。
/// 这就是 MessageLogPanel 里"来自 xxx"、以及监控页按会话统计的由来。
class ICommunicationDriver : public QObject {
    Q_OBJECT
public:
    explicit ICommunicationDriver(QObject *parent = nullptr) : QObject(parent) {}
    ~ICommunicationDriver() override = default;

    virtual QString driverType() const = 0;   // 与 CommunicationConfig::driverType 对应

    // 配置三件套：先校验（不改状态）、再设置、再读回。
    // validateConfiguration 的 reason 出参给用户看，成功时应保持为空
    virtual bool validateConfiguration(const CommunicationConfig &cfg, QString *reason) const = 0;
    virtual bool setConfiguration(const CommunicationConfig &cfg) = 0;
    virtual CommunicationConfig configuration() const = 0;

    /// open() 返回 true 仅表示操作成功发起；是否真正可用以 stateChanged(Connected) 为准。
    /// 所以 QML 侧按钮不能拿 open() 的返回值直接改"已连接"，必须等信号。
    virtual bool open() = 0;
    virtual void close() = 0;
    virtual bool isConnected() const = 0;
    virtual ConnectionState state() const = 0;

    /// 返回驱动接受写入的字节数；< 0 表示失败。
    /// 注意是"接受"不是"送达"——真正写出时会再发 bytesWritten。
    virtual qint64 sendData(qint64 channelId, const QByteArray &payload) = 0;

    virtual QList<qint64> channels() const = 0;                    // 当前所有通道号
    virtual QString channelName(qint64 channelId) const = 0;       // 通道显示名（TCP服务端用对端 IP:端口）

    // 可选能力：不是每个驱动都支持，ViewModel 通过 supportedOptions() 决定界面要不要显示
    virtual QStringList supportedOptions() const = 0;
    virtual bool setOption(const QString &key, const QVariant &value) = 0;
    virtual QVariant option(const QString &key) const = 0;

    /// 将驱动迁移到指定线程；必须在 open() 之前调用。
    /// 默认实现直接 QObject::moveToThread。串口收数据是阻塞读，所以实例会被挪到独立线程。
    virtual bool bindToThread(QThread *target) {
        if (target) moveToThread(target);
        return true;
    }
    virtual QThread *boundThread() const { return thread(); }

signals:
    void stateChanged(jjcom::core::ConnectionState state, const QString &detail);   // UI 唯一可信的状态来源
    void dataReceived(qint64 channelId, const QByteArray &data, qint64 timestampMs); // 收到数据（已切到 UI 线程）
    void bytesWritten(qint64 channelId, qint64 bytes);                               // 确认写出字节数
    void errorOccurred(const jjcom::core::CommunicationError &error);
    void channelAdded(qint64 channelId, const QString &name);    // 仅 TCP 服务端会用到
    void channelRemoved(qint64 channelId);
};

} // namespace jjcom::core

Q_DECLARE_INTERFACE(jjcom::core::ICommunicationDriver,
                    "jjcom.core.ICommunicationDriver/1.0")
// 声明成 Qt 接口，才能 qobject_cast<ICommunicationDriver*>(某个 QObject*)；
// 末尾的 /1.0 是接口版本号，改动接口签名后要跟着改

Q_DECLARE_METATYPE(jjcom::core::ConnectionState)
Q_DECLARE_METATYPE(jjcom::core::CommunicationError)
// 这两个类型要跨信号/跨线程传递（尤其 stateChanged 在驱动线程发、UI 线程收），必须先注册

#endif
