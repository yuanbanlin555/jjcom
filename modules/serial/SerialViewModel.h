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
class SerialViewModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString sessionKey READ sessionKey CONSTANT)
    Q_PROPERTY(QStringList availablePorts READ availablePorts NOTIFY availablePortsChanged)
    Q_PROPERTY(QStringList availablePortLabels READ availablePortLabels NOTIFY availablePortsChanged)
    Q_PROPERTY(QString portName READ portName WRITE setPortName NOTIFY portNameChanged)
    Q_PROPERTY(int baudRate READ baudRate WRITE setBaudRate NOTIFY baudRateChanged)
    Q_PROPERTY(int dataBits READ dataBits WRITE setDataBits NOTIFY dataBitsChanged)
    Q_PROPERTY(QString parity READ parity WRITE setParity NOTIFY parityChanged)
    Q_PROPERTY(QString stopBits READ stopBits WRITE setStopBits NOTIFY stopBitsChanged)
    Q_PROPERTY(QString flowControl READ flowControl WRITE setFlowControl NOTIFY flowControlChanged)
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

    Q_INVOKABLE void refreshPorts();
    Q_INVOKABLE bool openPort();
    Q_INVOKABLE void closePort();
    Q_INVOKABLE bool sendText(const QString &text);
    Q_INVOKABLE void clearMessages();

signals:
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
    void statsChanged();

private slots:
    void onDataReceived(qint64 channelId, const QByteArray &data, qint64 timestampMs);
    void onStateChanged(jjcom::core::ConnectionState state, const QString &detail);
    void onBytesWritten(qint64 channelId, qint64 bytes);
    void onErrorOccurred(const jjcom::core::CommunicationError &error);

private:
    void setLastError(const QString &message);
    void setStatusText(const QString &text);

    /// 读取本会话上一次使用的参数
    void loadSettings();
    /// 写单个参数；批量加载期间（m_loading）不落盘
    void saveSetting(const QString &key, const QVariant &value);

    std::unique_ptr<SerialDriver> m_driver;
    std::unique_ptr<jjcom::models::MessageLogModel> m_messages;

    jjcom::services::GlobalTrafficService *m_traffic = nullptr;
    jjcom::core::ConfigService             *m_config = nullptr;
    QString m_sessionKey;
    QString m_driverKey;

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
