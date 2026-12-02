#ifndef JJCOM_MODULES_UDP_UDPVIEWMODEL_H
#define JJCOM_MODULES_UDP_UDPVIEWMODEL_H

#include <memory>

#include <QObject>
#include <QString>
#include <QVariant>

#include "core/interfaces/ICommunicationDriver.h"
#include "models/MessageLogModel.h"

namespace jjcom::services { class GlobalTrafficService; }
namespace jjcom::core { class ConfigService; }

namespace jjcom::modules::udp {

class UdpDriver;

/// UDP ViewModel：本地绑定、目标地址、收发记录与统计
/// 注意这里用的是 bound（已绑定）而不是 connected：
/// UDP 没有"连接"这个概念，只有"本地端口是否 bind 成功"，
/// 所以连状态徽标绑的是 bound，成功时显示"已绑定"。
class UdpViewModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(int localPort READ localPort WRITE setLocalPort NOTIFY localPortChanged)      // 本地监听端口
    Q_PROPERTY(QString targetHost READ targetHost WRITE setTargetHost NOTIFY targetHostChanged)
    Q_PROPERTY(int targetPort READ targetPort WRITE setTargetPort NOTIFY targetPortChanged)  // 目标端口（可与本地不同）
    Q_PROPERTY(bool bound READ bound NOTIFY boundChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(bool hexDisplay READ hexDisplay WRITE setHexDisplay NOTIFY hexDisplayChanged)
    Q_PROPERTY(bool hexSend READ hexSend WRITE setHexSend NOTIFY hexSendChanged)
    Q_PROPERTY(jjcom::models::MessageLogModel *messages READ messages CONSTANT)
    Q_PROPERTY(qint64 rxBytes READ rxBytes NOTIFY statsChanged)
    Q_PROPERTY(qint64 txBytes READ txBytes NOTIFY statsChanged)
    Q_PROPERTY(int rxCount READ rxCount NOTIFY statsChanged)
    Q_PROPERTY(int txCount READ txCount NOTIFY statsChanged)
public:
    explicit UdpViewModel(jjcom::services::GlobalTrafficService *traffic,
                          jjcom::core::ConfigService *config,
                          QObject *parent = nullptr);
    ~UdpViewModel() override;

    int localPort() const { return m_localPort; }
    void setLocalPort(int port);

    QString targetHost() const { return m_targetHost; }
    void setTargetHost(const QString &host);

    int targetPort() const { return m_targetPort; }
    void setTargetPort(int port);

    bool bound() const { return m_bound; }
    QString statusText() const { return m_statusText; }
    QString lastError() const { return m_lastError; }

    bool hexDisplay() const { return m_hexDisplay; }
    void setHexDisplay(bool hex);

    bool hexSend() const { return m_hexSend; }
    void setHexSend(bool hex);

    jjcom::models::MessageLogModel *messages() const { return m_messages.get(); }

    qint64 rxBytes() const { return m_rxBytes; }
    qint64 txBytes() const { return m_txBytes; }
    int rxCount() const { return m_rxCount; }
    int txCount() const { return m_txCount; }

    Q_INVOKABLE bool bindPort();       // bind 本地端口；占用时 false + lastError
    Q_INVOKABLE void unbindPort();     // 解绑（界面上叫"解绑"而不是"断开"）
    Q_INVOKABLE bool sendText(const QString &text);   // 发到 targetHost:targetPort
    Q_INVOKABLE void clearMessages();

signals:
    // 与 Q_PROPERTY 的 NOTIFY 一一对应；漏一个，QML 上对应的绑定就永远不刷新
    void localPortChanged();
    void targetHostChanged();
    void targetPortChanged();
    void boundChanged();     // 绑定状态；“已绑定/未绑定”徽标绑的是它
    void statusTextChanged();
    void lastErrorChanged();
    void hexDisplayChanged();
    void hexSendChanged();
    void statsChanged();     // 收发字节/包数共用（界面只需整体刷新一栏）

private slots:
    // 驱动是通用的，channelId 对 UDP 恒为 0（UDP 没有"多个连接"的概念）
    void onDataReceived(qint64 channelId, const QByteArray &data, qint64 timestampMs);
    void onStateChanged(jjcom::core::ConnectionState state, const QString &detail);
    void onBytesWritten(qint64 channelId, qint64 bytes);   // 累积 txBytes / txCount
    void onErrorOccurred(const jjcom::core::CommunicationError &error);

private:
    void setLastError(const QString &message);   // 同时清/写 m_lastError 并 emit
    void setStatusText(const QString &text);

    /// 读取上一次使用的参数
    /// 读的过程中 m_loading = true，setter 不会把刚读出来的值再写一遍配置。
    void loadSettings();
    /// 写单个参数；批量加载期间不落盘
    void saveSetting(const QString &key, const QVariant &value);

    std::unique_ptr<UdpDriver> m_driver;   // 独占持有
    std::unique_ptr<jjcom::models::MessageLogModel> m_messages;
    jjcom::services::GlobalTrafficService *m_traffic = nullptr;   // 借用，由 AppContext 持有
    jjcom::core::ConfigService            *m_config = nullptr;
    bool m_loading = false;

    QString m_driverKey = QStringLiteral("udp#0");   // 单实例固定 key，监控页按它区分会话
    int     m_localPort = 8002;                      // 本地 bind 端口
    QString m_targetHost = QStringLiteral("127.0.0.1");
    int     m_targetPort = 8003;                     // 发送目标（和本地端口可以不同，这是 UDP 的常态）

    bool    m_bound = false;      // bind 成功才 true；驱动报 Error/Disconnected 时要回落
    QString m_statusText = QStringLiteral("未绑定");
    QString m_lastError;

    bool m_hexDisplay = false;
    bool m_hexSend = false;

    qint64 m_rxBytes = 0;
    qint64 m_txBytes = 0;
    int    m_rxCount = 0;
    int    m_txCount = 0;
};

} // namespace jjcom::modules::udp

#endif
