#ifndef JJCOM_MODULES_ATTITUDE_ATTITUDEVIEWMODEL_H
#define JJCOM_MODULES_ATTITUDE_ATTITUDEVIEWMODEL_H

#include <QObject>
#include <QStringList>
#include <QTimer>

#include "core/interfaces/ICommunicationDriver.h"
#include "modules/attitude/n200/nav_types.h"

namespace jjcom::core {
class CommunicationDriverFactory;
class ConfigService;
}

namespace jjcom::services {
class GlobalTrafficService;
}

// N200 驱动类沿用原 N200pro 工程写法，位于全局命名空间（不改动其源码结构）
class N200DeviceWorker;

namespace jjcom::modules::attitude {

/**
 * @brief 姿态仪表 ViewModel：N200Pro 惯导接入
 *
 * 数据链路：SerialDriver(串口) -> N200DeviceWorker(协议解析/单位换算/积分)
 *          -> navFrameReady(NavFrame) -> 本类按 30Hz 节流后暴露给 QML。
 *
 * 对外单位约定（与界面习惯一致）：
 *   - heading / pitch / roll：角度制；heading 0~360，0 为正北
 *   - gyro：°/s；accel：m/s²；mag：µT；temperature：℃；pressure：hPa
 */
class AttitudeViewModel : public QObject
{
    Q_OBJECT
    // ---- 串口连接 ----
    Q_PROPERTY(QStringList availablePorts READ availablePorts NOTIFY availablePortsChanged)
    Q_PROPERTY(QStringList availablePortLabels READ availablePortLabels NOTIFY availablePortsChanged)
    Q_PROPERTY(QString portName READ portName WRITE setPortName NOTIFY portNameChanged)
    Q_PROPERTY(int baudRate READ baudRate WRITE setBaudRate NOTIFY baudRateChanged)   // 默认 921600（N200Pro 出厂值）
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
    Q_PROPERTY(bool dataValid READ dataValid NOTIFY dataValidChanged)
    // dataValid 和 connected 是两件事：端口打开了但一帧都没收到时，界面显示"—"而不是 0
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

    // ---- 姿态角与四元数（一组一个信号，避免 30Hz 发十几次）----
    Q_PROPERTY(double heading READ heading NOTIFY attitudeChanged)   // 0~360，0=正北
    Q_PROPERTY(double pitch READ pitch NOTIFY attitudeChanged)
    Q_PROPERTY(double roll READ roll NOTIFY attitudeChanged)
    Q_PROPERTY(double quatW READ quatW NOTIFY attitudeChanged)
    Q_PROPERTY(double quatX READ quatX NOTIFY attitudeChanged)
    Q_PROPERTY(double quatY READ quatY NOTIFY attitudeChanged)
    Q_PROPERTY(double quatZ READ quatZ NOTIFY attitudeChanged)

    // ---- IMU 原始数据（另一组信号：界面上单独一个卡片）----
    Q_PROPERTY(double gyroX READ gyroX NOTIFY imuChanged)    // °/s
    Q_PROPERTY(double gyroY READ gyroY NOTIFY imuChanged)
    Q_PROPERTY(double gyroZ READ gyroZ NOTIFY imuChanged)
    Q_PROPERTY(double accelX READ accelX NOTIFY imuChanged)  // m/s²
    Q_PROPERTY(double accelY READ accelY NOTIFY imuChanged)
    Q_PROPERTY(double accelZ READ accelZ NOTIFY imuChanged)
    Q_PROPERTY(double magX READ magX NOTIFY imuChanged)      // µT
    Q_PROPERTY(double magY READ magY NOTIFY imuChanged)
    Q_PROPERTY(double magZ READ magZ NOTIFY imuChanged)

    Q_PROPERTY(double temperature READ temperature NOTIFY environmentChanged)   // ℃
    Q_PROPERTY(double pressure READ pressure NOTIFY environmentChanged)         // hPa（该固件恒为 0）

    Q_PROPERTY(double frameRate READ frameRate NOTIFY statsChanged)   // 实测帧率，正常 ~101Hz
    Q_PROPERTY(qint64 frameCount READ frameCount NOTIFY statsChanged)
    Q_PROPERTY(QStringList logLines READ logLines NOTIFY logChanged)  // 模块消息区，最多保留有限行

public:
    explicit AttitudeViewModel(jjcom::core::CommunicationDriverFactory *factory,
                               jjcom::services::GlobalTrafficService *traffic,
                               jjcom::core::ConfigService *config,
                               QObject *parent = nullptr);
    ~AttitudeViewModel() override;

    QStringList availablePorts() const { return m_ports; }
    QStringList availablePortLabels() const { return m_portLabels; }
    QString portName() const { return m_portName; }
    int baudRate() const { return m_baudRate; }
    bool connected() const { return m_connected; }
    bool dataValid() const { return m_dataValid; }
    QString statusText() const { return m_statusText; }
    QString lastError() const { return m_lastError; }

    double heading() const { return m_heading; }
    double pitch() const { return m_pitch; }
    double roll() const { return m_roll; }
    double quatW() const { return m_quatW; }
    double quatX() const { return m_quatX; }
    double quatY() const { return m_quatY; }
    double quatZ() const { return m_quatZ; }

    double gyroX() const { return m_gyroX; }
    double gyroY() const { return m_gyroY; }
    double gyroZ() const { return m_gyroZ; }
    double accelX() const { return m_accelX; }
    double accelY() const { return m_accelY; }
    double accelZ() const { return m_accelZ; }
    double magX() const { return m_magX; }
    double magY() const { return m_magY; }
    double magZ() const { return m_magZ; }

    double temperature() const { return m_temperature; }
    double pressure() const { return m_pressure; }

    double frameRate() const { return m_frameRate; }
    qint64 frameCount() const { return m_frameCount; }
    QStringList logLines() const { return m_logLines; }

    void setPortName(const QString &name);
    void setBaudRate(int baud);

    Q_INVOKABLE void refreshPorts();
    /// 打开串口并启动 100Hz HI91 输出；失败时 lastError 有原因
    Q_INVOKABLE bool openPort();
    Q_INVOKABLE void closePort();
    /// CONFIG ATT RST 3：自动校平（模块必须静止）
    Q_INVOKABLE void levelAttitude();
    Q_INVOKABLE void clearLog();

signals:
    // 一共 12 个信号，按"什么时候会变"分组，不是按属性分组：
    // 30Hz 刷新时只发 attitudeChanged + imuChanged，其余按事件发，避免每帧轰 QML 十几次
    void availablePortsChanged();
    void portNameChanged();
    void baudRateChanged();
    void connectedChanged();
    void dataValidChanged();      // 首帧到达才置 true，界面据此从"—"切成数字
    void statusTextChanged();
    void lastErrorChanged();
    void attitudeChanged();       // 7 个姿态属性共用
    void imuChanged();            // 9 个 IMU 属性共用
    void environmentChanged();    // 温度 + 气压
    void statsChanged();          // 帧率 + 帧数（1 秒一次）
    void logChanged();            // 模块消息区

private slots:
    // ---- 来自 N200DeviceWorker 的帧 ----
    void onNavFrame(const NavFrame &frame);
    // 100Hz 的帧进来后只存到 m_latest，不直接推 QML；由 applyLatest()（30Hz）统一推送
    // ---- 来自驱动的连接事件 ----
    void onPortOpened(bool success, const QString &msg);
    void onPortClosed();
    void onStatusMessage(const QString &msg);
    void onAsciiLog(const QString &line);      // 模块吐的 ASCII 调试日志，进"模块消息"列表
    void onCmdAck();                           // 命令被模块确认（CONFIG 类命令）
    void onCmdError();
    void onDriverError(const jjcom::core::CommunicationError &error);
    /// 原始字节（驱动按 20ms 聚合上报）转发给数据监控
    void onDriverBytes(qint64 channelId, const QByteArray &data, qint64 timestampMs);
    /// ASCII 命令发出后累计发送字节
    void onRawTx(const QByteArray &data);      // 没有这个，监控页上姿态会话的 TX 永远是 0
    void applyLatest();                        // 30Hz 定时器：把最新帧推给属性并发信号
    void updateFrameRate();                    // 1 秒定时器：算实测帧率

private:
    void saveSetting(const QString &key, const QVariant &value);
    void loadSettings();
    void setStatusText(const QString &text);
    void setLastError(const QString &message);
    void setDataValid(bool valid);
    void appendLog(const QString &line);

    jjcom::core::ICommunicationDriver *m_driver = nullptr;   // 由工厂造的串口驱动，父对象 this
    N200DeviceWorker                   *m_worker = nullptr;  // 协议解析/积分工作对象
    jjcom::services::GlobalTrafficService *m_traffic = nullptr;
    jjcom::core::ConfigService         *m_config = nullptr;
    QString                             m_driverKey = QStringLiteral("attitude#0");  // 监控页里的 key

    QStringList m_ports;
    QStringList m_portLabels;   // 与 m_ports 对齐，显示友好名
    QString     m_portName;
    int         m_baudRate = 921600;   // N200Pro 默认 921600，不是 115200

    bool    m_connected = false;
    bool    m_dataValid = false;
    bool    m_loading = false;
    QString m_statusText = QStringLiteral("未打开");
    QString m_lastError;

    // 最新一帧（30Hz 节流前只缓存，不直接推给 QML）
    NavFrame m_latest;
    bool     m_hasFrame = false;

    double m_heading = 0.0;
    double m_pitch = 0.0;
    double m_roll = 0.0;
    double m_quatW = 1.0;
    double m_quatX = 0.0;
    double m_quatY = 0.0;
    double m_quatZ = 0.0;

    double m_gyroX = 0.0;
    double m_gyroY = 0.0;
    double m_gyroZ = 0.0;
    double m_accelX = 0.0;
    double m_accelY = 0.0;
    double m_accelZ = 0.0;
    double m_magX = 0.0;
    double m_magY = 0.0;
    double m_magZ = 0.0;

    double m_temperature = 0.0;
    double m_pressure = 0.0;

    double m_frameRate = 0.0;
    qint64 m_frameCount = 0;
    qint64 m_framesSinceTick = 0;   // 只用于算帧率：每秒清零，除以上一 tick 的耗时

    QStringList m_logLines;   // 模块消息，追加时超过上限从头丢

    QTimer m_uiTimer;     // 30Hz：applyLatest()
    QTimer m_rateTimer;   // 1Hz：updateFrameRate()
    // 注意这两个是**按值**的 QTimer 成员，不是指针：不需要 new/delete，随对象析构
};

} // namespace jjcom::modules::attitude

#endif // JJCOM_MODULES_ATTITUDE_ATTITUDEVIEWMODEL_H
