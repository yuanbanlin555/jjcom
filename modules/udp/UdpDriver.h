#ifndef JJCOM_MODULES_UDP_UDPDRIVER_H
#define JJCOM_MODULES_UDP_UDPDRIVER_H

#include <QStringList>

#include "core/communication/CommunicationDriverBase.h"

class QUdpSocket;

namespace jjcom::modules::udp {

/// UDP 驱动：绑定本地端口收发数据报，发送目标由配置指定
/// 无连接协议的特殊之处：
///   "打开"= bind 本地端口，"关闭"= unbind；
///   收发不需要对端在线，所以 state 永远是 Connected 或 Disconnected，
///   不会出现 Connecting/Disconnecting 这些中间态。
class UdpDriver : public jjcom::core::CommunicationDriverBase {
    Q_OBJECT
public:
    explicit UdpDriver(QObject *parent = nullptr);
    ~UdpDriver() override;

    QString driverType() const override { return QStringLiteral("udp"); }

    // 校验本地端口/目标地址/目标端口
    bool validateConfiguration(const jjcom::core::CommunicationConfig &cfg, QString *reason) const override;
    bool setConfiguration(const jjcom::core::CommunicationConfig &cfg) override;
    jjcom::core::CommunicationConfig configuration() const override { return m_config; }

    QList<qint64> channels() const override { return QList<qint64>{0}; }   // UDP 只有一条"通道"
    QString channelName(qint64 channelId) const override;

    QStringList supportedOptions() const override;
    bool setOption(const QString &key, const QVariant &value) override;
    QVariant option(const QString &key) const override;

    int boundPort() const;   // 实际绑上的端口（配 0 时系统会随机分配，界面要显示真值）

protected:
    bool doOpen(QString *error) override;      // bind，端口被占用时 error 里给原因
    void doClose() override;                   // 解绑
    qint64 doWrite(qint64 channelId, const QByteArray &payload) override;   // writeDatagram 到目标地址

private:
    QUdpSocket *m_socket = nullptr;
    int         m_localPort = 8002;                              // 本地监听端口
    QString     m_targetHost = QStringLiteral("127.0.0.1");      // 默认回环，实际用要改成设备 IP
    int         m_targetPort = 8003;                             // 目标端口（可与本地不同）
};

} // namespace jjcom::modules::udp

#endif
