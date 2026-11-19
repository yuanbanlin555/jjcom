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
    Q_PROPERTY(QStringList availablePorts READ availablePorts NOTIFY availablePortsChanged)
    Q_PROPERTY(QStringList availablePortLabels READ availablePortLabels NOTIFY availablePortsChanged)
    Q_PROPERTY(QString portName READ portName WRITE setPortName NOTIFY portNameChanged)
    Q_PROPERTY(int baudRate READ baudRate WRITE setBaudRate NOTIFY baudRateChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
    Q_PROPERTY(bool dataValid READ dataValid NOTIFY dataValidChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

    Q_PROPERTY(double heading READ heading NOTIFY attitudeChanged)
    Q_PROPERTY(double pitch READ pitch NOTIFY attitudeChanged)
    Q_PROPERTY(double roll READ roll NOTIFY attitudeChanged)
    Q_PROPERTY(double quatW READ quatW NOTIFY attitudeChanged)
    Q_PROPERTY(double quatX READ quatX NOTIFY attitudeChanged)
    Q_PROPERTY(double quatY READ quatY NOTIFY attitudeChanged)
    Q_PROPERTY(double quatZ READ quatZ NOTIFY attitudeChanged)

    Q_PROPERTY(double gyroX READ gyroX NOTIFY imuChanged)
    Q_PROPERTY(double gyroY READ gyroY NOTIFY imuChanged)
    Q_PROPERTY(double gyroZ READ gyroZ NOTIFY imuChanged)
    Q_PROPERTY(double accelX READ accelX NOTIFY imuChanged)
    Q_PROPERTY(double accelY READ accelY NOTIFY imuChanged)
    Q_PROPERTY(double accelZ READ accelZ NOTIFY imuChanged)
    Q_PROPERTY(double magX READ magX NOTIFY imuChanged)
    Q_PROPERTY(double magY READ magY NOTIFY imuChanged)
    Q_PROPERTY(double magZ READ magZ NOTIFY imuChanged)

    Q_PROPERTY(double temperature READ temperature NOTIFY environmentChanged)
    Q_PROPERTY(double pressure READ pressure NOTIFY environmentChanged)

    Q_PROPERTY(double frameRate READ frameRate NOTIFY statsChanged)
    Q_PROPERTY(qint64 frameCount READ frameCount NOTIFY statsChanged)
    Q_PROPERTY(QStringList logLines READ logLines NOTIFY logChanged)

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
    void availablePortsChanged();
    void portNameChanged();
    void baudRateChanged();
    void connectedChanged();
    void dataValidChanged();
    void statusTextChanged();
    void lastErrorChanged();
    void attitudeChanged();
    void imuChanged();
    void environmentChanged();
    void statsChanged();
    void logChanged();

private slots:
    void onNavFrame(const NavFrame &frame);
    void onPortOpened(bool success, const QString &msg);
    void onPortClosed();
    void onStatusMessage(const QString &msg);
    void onAsciiLog(const QString &line);
    void onCmdAck();
    void onCmdError();
    void onDriverError(const jjcom::core::CommunicationError &error);
    /// 原始字节（驱动按 20ms 聚合上报）转发给数据监控
    void onDriverBytes(qint64 channelId, const QByteArray &data, qint64 timestampMs);
    /// ASCII 命令发出后累计发送字节
    void onRawTx(const QByteArray &data);
    void applyLatest();
    void updateFrameRate();

private:
    void saveSetting(const QString &key, const QVariant &value);
    void loadSettings();
    void setStatusText(const QString &text);
    void setLastError(const QString &message);
    void setDataValid(bool valid);
    void appendLog(const QString &line);

    jjcom::core::ICommunicationDriver *m_driver = nullptr;
    N200DeviceWorker                   *m_worker = nullptr;
    jjcom::services::GlobalTrafficService *m_traffic = nullptr;
    jjcom::core::ConfigService         *m_config = nullptr;
    QString                             m_driverKey = QStringLiteral("attitude#0");

    QStringList m_ports;
    QStringList m_portLabels;
    QString     m_portName;
    int         m_baudRate = 921600;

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
    qint64 m_framesSinceTick = 0;

    QStringList m_logLines;

    QTimer m_uiTimer;
    QTimer m_rateTimer;
};

} // namespace jjcom::modules::attitude

#endif // JJCOM_MODULES_ATTITUDE_ATTITUDEVIEWMODEL_H
