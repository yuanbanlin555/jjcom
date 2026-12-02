#ifndef JJCOM_MODULES_TCP_CLIENT_TCPCLIENTVIEWMODEL_H
#define JJCOM_MODULES_TCP_CLIENT_TCPCLIENTVIEWMODEL_H

#include <memory>

#include <QObject>
#include <QString>
#include <QVariant>

#include "core/interfaces/ICommunicationDriver.h"
#include "models/MessageLogModel.h"

namespace jjcom::services { class GlobalTrafficService; }
namespace jjcom::core { class ConfigService; }

namespace jjcom::modules::tcp_client {

class TcpClientDriver;

/// TCP 客户端 ViewModel：地址配置、连接开关、收发记录与统计
/// 单实例（单连接），和串口的"多会话"不同 —— 这个页面永远只有一条 TCP 连接。
/// 结构上就是 SerialViewModel 的简化版：少了端口枚举与波特率那堆参数，其余一一对应。
class TcpClientViewModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString host READ host WRITE setHost NOTIFY hostChanged)     // 服务器地址
    Q_PROPERTY(int port READ port WRITE setPort NOTIFY portChanged)         // 端口（int 类型，QML 那边要 parseInt 转换）
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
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
    explicit TcpClientViewModel(jjcom::services::GlobalTrafficService *traffic,
                                jjcom::core::ConfigService *config,
                                QObject *parent = nullptr);
    ~TcpClientViewModel() override;

    // 下面这一串全是内联 getter：QML 里写 `viewModel.host` 时就是调这里，不是变量访问
    QString host() const { return m_host; }
    void setHost(const QString &host);   // 会落盘到配置（下次打开自动恢复）

    int port() const { return m_port; }
    void setPort(int port);

    bool connected() const { return m_connected; }
    QString statusText() const { return m_statusText; }   // 显示在连接徽标上的文字
    QString lastError() const { return m_lastError; }     // 只保留最近一条错误，不下发历史

    bool hexDisplay() const { return m_hexDisplay; }
    void setHexDisplay(bool hex);   // 只影响显示格式（日志区按 HEX 还是 UTF-8 展示），不改数据

    bool hexSend() const { return m_hexSend; }
    void setHexSend(bool hex);      // 影响 sendText 的解析方式（"AA BB" 还是纯文本）

    jjcom::models::MessageLogModel *messages() const { return m_messages.get(); }

    qint64 rxBytes() const { return m_rxBytes; }
    qint64 txBytes() const { return m_txBytes; }
    int rxCount() const { return m_rxCount; }
    int txCount() const { return m_txCount; }

    Q_INVOKABLE bool connectToServer();      // 发起连接（异步，true 只表示发起成功）
    Q_INVOKABLE void disconnectFromServer(); // 主动断开
    Q_INVOKABLE bool sendText(const QString &text);
    Q_INVOKABLE void clearMessages();

signals:
    // 每个 Q_PROPERTY 末尾写的 NOTIFY 必须在这里有一个同名信号，
    // 否则 QML 绑定不会刷新（编译能过，界面就是不动 —— 这是 QML 最常见的"假 bug"）。
    void hostChanged();
    void portChanged();
    void connectedChanged();
    void statusTextChanged();
    void lastErrorChanged();
    void hexDisplayChanged();
    void hexSendChanged();
    void statsChanged();   // 四个统计量共用一个信号：任一变化就整体重算，省得写 4 个

private slots:
    // 接驱动信号：数据/状态/写出确认/错误
    void onDataReceived(qint64 channelId, const QByteArray &data, qint64 timestampMs);
    void onStateChanged(jjcom::core::ConnectionState state, const QString &detail);
    // 连上/断开唯一入口：m_connected 只在这里改（因为 socket 可能自己断）
    void onBytesWritten(qint64 channelId, qint64 bytes);
    void onErrorOccurred(const jjcom::core::CommunicationError &error);

private:
    void setLastError(const QString &message);
    void setStatusText(const QString &text);

    /// 读取上一次使用的参数
    void loadSettings();
    /// 写单个参数；批量加载期间不落盘
    void saveSetting(const QString &key, const QVariant &value);

    std::unique_ptr<TcpClientDriver> m_driver;   // 独占持有
    std::unique_ptr<jjcom::models::MessageLogModel> m_messages;
    jjcom::services::GlobalTrafficService *m_traffic = nullptr;   // 借用
    jjcom::core::ConfigService            *m_config = nullptr;
    bool m_loading = false;   // 批量加载配置时置 true，避免 setter 又把值写回去

    QString m_driverKey = QStringLiteral("tcp_client#0");   // 固定 key（单实例，不需要序号）
    QString m_host = QStringLiteral("127.0.0.1");
    int     m_port = 8000;

    bool    m_connected = false;
    QString m_statusText = QStringLiteral("未连接");
    QString m_lastError;

    bool m_hexDisplay = false;
    bool m_hexSend = false;

    qint64 m_rxBytes = 0;
    qint64 m_txBytes = 0;
    int    m_rxCount = 0;
    int    m_txCount = 0;
};

} // namespace jjcom::modules::tcp_client

#endif
