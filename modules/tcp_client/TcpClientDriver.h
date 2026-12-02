#ifndef JJCOM_MODULES_TCP_CLIENT_TCPCLIENTDRIVER_H
#define JJCOM_MODULES_TCP_CLIENT_TCPCLIENTDRIVER_H

#include <QStringList>

#include "core/communication/CommunicationDriverBase.h"

class QTcpSocket;

namespace jjcom::modules::tcp_client {

/// TCP 客户端驱动（QTcpSocket，异步事件驱动，运行在 GUI 线程）
/// 和串口驱动的最大区别：这里没有自己的读线程 —— QTcpSocket 是信号驱动的，
/// readyRead 一来就在事件循环里收数据，所以这个驱动不需要 bindToThread。
class TcpClientDriver : public jjcom::core::CommunicationDriverBase {
    Q_OBJECT
public:
    explicit TcpClientDriver(QObject *parent = nullptr);
    ~TcpClientDriver() override;

    QString driverType() const override { return QStringLiteral("tcp_client"); }

    // 校验主机名/IP 格式与端口范围；失败时 reason 给中文提示
    bool validateConfiguration(const jjcom::core::CommunicationConfig &cfg, QString *reason) const override;
    bool setConfiguration(const jjcom::core::CommunicationConfig &cfg) override;   // 只存 host/port，不重建 socket
    jjcom::core::CommunicationConfig configuration() const override { return m_config; }

    QList<qint64> channels() const override { return QList<qint64>{0}; }
    QString channelName(qint64 channelId) const override;

    // 客户端没有可切换的选项，返回空
    QStringList supportedOptions() const override;
    bool setOption(const QString &key, const QVariant &value) override;
    QVariant option(const QString &key) const override;

protected:
    bool doOpen(QString *error) override;       // connectToHost，立即返回，不阻塞 —— 所以 open() 成功≠已连上
    void doClose() override;                    // disconnectFromHost + 等断开
    qint64 doWrite(qint64 channelId, const QByteArray &payload) override;   // write() 返回接受字节数

private:
    QTcpSocket *m_socket = nullptr;   // 父对象设为 this，随驱动一起销毁
    QString     m_host;               // 延迟到 doOpen 才用
    quint16     m_port = 0;
};

} // namespace jjcom::modules::tcp_client

#endif
