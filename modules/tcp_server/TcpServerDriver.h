#ifndef JJCOM_MODULES_TCP_SERVER_TCPSERVERDRIVER_H
#define JJCOM_MODULES_TCP_SERVER_TCPSERVERDRIVER_H

#include <QHash>
#include <QStringList>

#include "core/communication/CommunicationDriverBase.h"

class QTcpServer;
class QTcpSocket;

namespace jjcom::modules::tcp_server {

/// TCP 服务端驱动：监听端口，每个接入客户端映射为一个 channel
/// 唯一"一驱动多通道"的实现：
///   channelId 从 1 开始自增，每个连进来的客户端占一个；
///   sendData(channelId, ...) 发给指定客户端，
///   界面上的"全部客户端"就是遍历 m_clients 逐个写。
class TcpServerDriver : public jjcom::core::CommunicationDriverBase {
    Q_OBJECT
public:
    explicit TcpServerDriver(QObject *parent = nullptr);
    ~TcpServerDriver() override;

    QString driverType() const override { return QStringLiteral("tcp_server"); }

    bool validateConfiguration(const jjcom::core::CommunicationConfig &cfg, QString *reason) const override;
    bool setConfiguration(const jjcom::core::CommunicationConfig &cfg) override;   // 改监听地址/端口
    jjcom::core::CommunicationConfig configuration() const override { return m_config; }

    QList<qint64> channels() const override;                       // 当前所有在线客户端的 channelId
    QString channelName(qint64 channelId) const override;          // "192.168.4.20:51234" 这种

    QStringList supportedOptions() const override;
    bool setOption(const QString &key, const QVariant &value) override;
    QVariant option(const QString &key) const override;

protected:
    bool doOpen(QString *error) override;      // listen()，地址被占用时往 error 写原因
    void doClose() override;                   // 停监听 + 断开并销毁所有客户端
    qint64 doWrite(qint64 channelId, const QByteArray &payload) override;

private:
    void setupClient(QTcpSocket *socket);
    // 新连接到达时调：分配 channelId、登记名字、接 readyRead/disconnected，
    // 并 emit channelAdded —— 界面的"在线客户端数"就是这么来的

    QTcpServer *m_server = nullptr;
    QHash<qint64, QTcpSocket *> m_clients;      // channelId -> socket
    QHash<qint64, QString>      m_clientNames;  // channelId -> "ip:port"，channelName() 查这里
    qint64  m_nextId = 1;                       // 从 1 开始，0 留给"全部客户端"这种伪通道
    QString m_listenAddress = QStringLiteral("0.0.0.0");   // 默认监听所有网卡
    int     m_port = 8001;
};

} // namespace jjcom::modules::tcp_server

#endif
