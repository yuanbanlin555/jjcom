#ifndef JJCOM_MODULES_SERIAL_SERIALVIEWMODEL_H
#define JJCOM_MODULES_SERIAL_SERIALVIEWMODEL_H

#include <memory>

#include <QObject>
#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVariant>

#include "core/interfaces/ICommunicationDriver.h"
#include "models/MessageLogModel.h"

namespace jjcom::services {
class GlobalTrafficService;
}

namespace jjcom::core {
class ConfigService;
}

namespace jjcom::modules::serial {

class SerialDriver;

/// 串口页面 ViewModel：端口枚举、参数配置、开关、收发、统计。
/// 一个实例 = 一个标签页/一个串口会话，持有自己的 SerialDriver 和自己的收发记录，
/// 所以开两个会话能同时收发两个端口。
/// QML 里页面不直接持有它，而是通过 SerialSessions.activeViewModel 拿当前那个（见 SerialSessionManager.h）。
class SerialViewModel : public QObject {
    Q_OBJECT
    // ---- 会话标识与端口枚举 ----
    Q_PROPERTY(QString sessionKey READ sessionKey CONSTANT)   // "serial#0"，整个生命周期不变
    Q_PROPERTY(QStringList availablePorts READ availablePorts NOTIFY availablePortsChanged)
    Q_PROPERTY(QStringList availablePortLabels READ availablePortLabels NOTIFY availablePortsChanged)
    // 上面两个共用 availablePortsChanged：它们永远同时更新（下标一一对应）
    // ---- 串口参数（连上之后全部只读，UI 里 enabled: !connected 就是这个意思）----
    Q_PROPERTY(QString portName READ portName WRITE setPortName NOTIFY portNameChanged)
    Q_PROPERTY(int baudRate READ baudRate WRITE setBaudRate NOTIFY baudRateChanged)
    Q_PROPERTY(int dataBits READ dataBits WRITE setDataBits NOTIFY dataBitsChanged)
    Q_PROPERTY(QString parity READ parity WRITE setParity NOTIFY parityChanged)        // "None"/"Odd"/"Even"
    Q_PROPERTY(QString stopBits READ stopBits WRITE setStopBits NOTIFY stopBitsChanged) // "1"/"1.5"/"2"（字符串，因为有 1.5）
    Q_PROPERTY(QString flowControl READ flowControl WRITE setFlowControl NOTIFY flowControlChanged)
    // ---- 连接状态 ----
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)       // 初值 false；打开成功后置 true
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)  // "已连接 COM5 @921600"
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)     // 非空时界面弹错误框
    // ---- 显示模式 ----
    Q_PROPERTY(bool hexDisplay READ hexDisplay WRITE setHexDisplay NOTIFY hexDisplayChanged)
    Q_PROPERTY(bool hexSend READ hexSend WRITE setHexSend NOTIFY hexSendChanged)
    Q_PROPERTY(jjcom::models::MessageLogModel *messages READ messages CONSTANT)
    // messages 是 CONSTANT：模型对象不换，内容变化由模型自己发 dataChanged
    // ---- 统计 ----
    Q_PROPERTY(qint64 rxBytes READ rxBytes NOTIFY statsChanged)
    Q_PROPERTY(qint64 txBytes READ txBytes NOTIFY statsChanged)
    Q_PROPERTY(int rxCount READ rxCount NOTIFY statsChanged)       // 包数
    Q_PROPERTY(int txCount READ txCount NOTIFY statsChanged)
public:
    explicit SerialViewModel(jjcom::services::GlobalTrafficService *traffic,
                             jjcom::core::ConfigService *config,
                             const QString &sessionKey,
                             QObject *parent = nullptr);
    ~SerialViewModel() override;

    QString sessionKey() const { return m_sessionKey; }

    QStringList availablePorts() const { return m_ports; }
    /// 与 availablePorts 一一对应的显示名（含系统友好名），供下拉框展示
    QStringList availablePortLabels() const { return m_portLabels; }
    QString portName() const { return m_portName; }
    void setPortName(const QString &name);

    int baudRate() const { return m_baudRate; }
    void setBaudRate(int baud);

    int dataBits() const { return m_dataBits; }
    void setDataBits(int bits);

    QString parity() const { return m_parity; }
    void setParity(const QString &parity);

    QString stopBits() const { return m_stopBits; }
    void setStopBits(const QString &stopBits);

    QString flowControl() const { return m_flowControl; }
    void setFlowControl(const QString &flow);

    bool connected() const { return m_connected; }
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

    Q_INVOKABLE void refreshPorts();   // 重新枚举串口，同时刷新 availablePorts/Labels
    Q_INVOKABLE bool openPort();       // 校验+配置+打开驱动；失败时返回 false 且 lastError 有内容
    Q_INVOKABLE void closePort();      // 主动关闭（用户点按钮）；拔线导致的关闭走 onStateChanged
    Q_INVOKABLE bool sendText(const QString &text);   // text 会按 hexSend 决定是否当 HEX 解析
    Q_INVOKABLE void clearMessages();                 // 清空收发记录（不影响统计）

signals:
    // 每个 Q_PROPERTY 的 NOTIFY 都要在这里列一个；漏了的属性 QML 侧永远不刷新
    void availablePortsChanged();
    void portNameChanged();
    void baudRateChanged();
    void dataBitsChanged();
    void parityChanged();
    void stopBitsChanged();
    void flowControlChanged();
    void connectedChanged();
    void statusTextChanged();
    void lastErrorChanged();
    void hexDisplayChanged();
    void hexSendChanged();
    void statsChanged();     // 四个统计量共用一个：它们总是一起变，避免每收一包发四个信号

private slots:
    // 四个槽直接接驱动的四个信号（在构造函数里 connect 好）
    void onDataReceived(qint64 channelId, const QByteArray &data, qint64 timestampMs);
    // 收到数据：写 MessageLogModel + 累加 rxBytes/rxCount + publish 给监控页
    void onStateChanged(jjcom::core::ConnectionState state, const QString &detail);
    // 状态变化的唯一入口：拔线、对端断开都会走到这里，所以 m_connected 只能在这里改
    void onBytesWritten(qint64 channelId, qint64 bytes);
    void onErrorOccurred(const jjcom::core::CommunicationError &error);

private:
    void setLastError(const QString &message);
    void setStatusText(const QString &text);

    /// 读取本会话上一次使用的参数
    void loadSettings();
    /// 写单个参数；批量加载期间（m_loading）不落盘
    void saveSetting(const QString &key, const QVariant &value);

    // 驱动与记录模型都由本 ViewModel 独占持有（unique_ptr），随会话销毁一起释放
    std::unique_ptr<SerialDriver> m_driver;
    std::unique_ptr<jjcom::models::MessageLogModel> m_messages;

    jjcom::services::GlobalTrafficService *m_traffic = nullptr;   // 借用：发布收发统计给监控页
    jjcom::core::ConfigService             *m_config = nullptr;   // 借用：记住上次的参数
    QString m_sessionKey;   // "serial#0"，SessionRegistry 里的键
    QString m_driverKey;    // 发到 GlobalTrafficService 的键（当前就等于 sessionKey，单独存是为了以后能分离）

    bool m_loading = false;   // true 表示正在批量加载，避免逐项回写

    QStringList m_ports;
    QStringList m_portLabels;   // 与 m_ports 对齐，展示用（COM3 -> USB-SERIAL CH340 (COM3)）
    QString     m_portName;
    int         m_baudRate = 115200;
    int         m_dataBits = 8;
    QString     m_parity = QStringLiteral("None");
    QString     m_stopBits = QStringLiteral("1");
    QString     m_flowControl = QStringLiteral("None");

    bool    m_connected = false;
    QString m_statusText = QStringLiteral("未打开");
    QString m_lastError;

    bool m_hexDisplay = false;
    bool m_hexSend = false;

    qint64 m_rxBytes = 0;
    qint64 m_txBytes = 0;
    int    m_rxCount = 0;
    int    m_txCount = 0;
};

} // namespace jjcom::modules::serial

#endif
