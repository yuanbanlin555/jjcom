#ifndef JJCOM_MODULES_OTA_OTAVIEWMODEL_H
#define JJCOM_MODULES_OTA_OTAVIEWMODEL_H

#include <memory>

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>

class QTimer;
class QTcpSocket;

namespace jjcom::core {
class ConfigService;
}

namespace jjcom::modules::serial {
class SerialDriver;
}

namespace jjcom::modules::ota {

/// STM32 Bootloader 串口 OTA 页面 ViewModel。
/// 协议来源：OTA 项目 child/ota.cpp（ASCII 命令 'u'/'H'/'B'/'D'/'E'/'R'/'x' + 单字节 ACK）。
class OtaViewModel : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY modeChanged)
    Q_PROPERTY(QStringList availablePorts READ availablePorts NOTIFY availablePortsChanged)
    Q_PROPERTY(QString portName READ portName WRITE setPortName NOTIFY portNameChanged)
    Q_PROPERTY(int baudRate READ baudRate WRITE setBaudRate NOTIFY baudRateChanged)
    Q_PROPERTY(QString esp32Address READ esp32Address WRITE setEsp32Address NOTIFY esp32AddressChanged)

    Q_PROPERTY(QString filePath READ filePath NOTIFY fileInfoChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY fileInfoChanged)
    Q_PROPERTY(qint64 fileSize READ fileSize NOTIFY fileInfoChanged)
    Q_PROPERTY(QString crcText READ crcText NOTIFY fileInfoChanged)
    Q_PROPERTY(bool signedPackage READ signedPackage NOTIFY fileInfoChanged)
    Q_PROPERTY(bool hasFile READ hasFile NOTIFY fileInfoChanged)

    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(int progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString progressDetail READ progressDetail NOTIFY progressChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QStringList logs READ logs NOTIFY logsChanged)

public:
    explicit OtaViewModel(jjcom::core::ConfigService *config = nullptr, QObject *parent = nullptr);
    ~OtaViewModel() override;

    QString     mode() const { return m_mode; }
    void        setMode(const QString &mode);

    QStringList availablePorts() const { return m_ports; }
    QString     portName() const { return m_portName; }
    void        setPortName(const QString &name);

    int  baudRate() const { return m_baudRate; }
    void setBaudRate(int baud);

    QString esp32Address() const { return m_esp32Address; }
    void    setEsp32Address(const QString &address);

    QString filePath() const { return m_filePath; }
    QString fileName() const { return m_fileName; }
    qint64  fileSize() const { return m_fileSize; }
    QString crcText() const { return m_crcText; }
    bool    signedPackage() const { return m_signedPackage; }
    bool    hasFile() const { return !m_fileData.isEmpty(); }

    bool    running() const { return m_running; }
    int     progress() const { return m_progress; }
    QString progressDetail() const { return m_progressDetail; }
    QString statusText() const { return m_statusText; }
    QStringList logs() const { return m_logs; }

    Q_INVOKABLE void refreshPorts();
    Q_INVOKABLE void selectFile(const QUrl &url);
    Q_INVOKABLE void clearLogs();
    Q_INVOKABLE void start();
    Q_INVOKABLE void cancel();

signals:
    void modeChanged();
    void availablePortsChanged();
    void portNameChanged();
    void baudRateChanged();
    void esp32AddressChanged();
    void fileInfoChanged();
    void runningChanged();
    void progressChanged();
    void statusTextChanged();
    void logsChanged();

private:
    enum class Channel { Serial, Tcp };
    enum class State {
        Idle,
        WaitingHeadAck,
        WaitingBeginAck,
        WaitingDataAck,
        WaitingEndAck,
        Done,
        Error
    };

    bool loadFile(const QString &path);

    void startSerialUpgrade();
    void startTcpUpgrade();

    void sendHead();
    void sendBegin();
    void sendDataBlock();
    void sendEnd();
    void sendReset();

    void handleByte(quint8 byte);
    void ackOk();
    void ackError();
    void sendCancelAndFinish();
    void finishError(const QString &reason, bool delayTcpClose = false);
    void finishSuccess();
    void onAckTimeout();

    void onSerialData(const QByteArray &data);
    void onSerialError(const QString &message);
    void onTcpConnected();
    void onTcpReadyRead();
    void onTcpDisconnected();
    void onTcpError(int socketError);

    void writeTransport(const QByteArray &data);
    void closeSerial();
    void hardCloseTcp();
    bool frameInFlight() const;

    void setRunning(bool running);
    void setProgress(int percent, qint64 sent, qint64 total);
    void setStatus(const QString &text);
    void appendLog(const QString &level, const QString &message);

    static QByteArray packU32BE(quint32 value);
    static QByteArray packU16BE(quint16 value);
    static quint32 calcCrc32(const QByteArray &data);

    std::unique_ptr<jjcom::modules::serial::SerialDriver> m_serial;
    jjcom::core::ConfigService *m_config = nullptr;
    QTimer     *m_ackTimer = nullptr;
    QTcpSocket *m_tcpSocket = nullptr;

    Channel m_channel = Channel::Serial;
    State   m_state = State::Idle;

    QByteArray m_fileData;   // 固件体（已剥离 108 字节签名头）
    QByteArray m_sigHeader;  // .ota 签名头
    QString    m_filePath;
    QString    m_fileName;
    qint64     m_fileSize = 0;
    quint32    m_crc32 = 0;
    QString    m_crcText;
    bool       m_signedPackage = false;

    qint64  m_offset = 0;
    bool    m_cancelled = false;
    bool    m_cancelPending = false;
    bool    m_running = false;
    int     m_progress = 0;
    QString m_progressDetail = QStringLiteral("0 / 0 bytes");
    QString m_statusText = QStringLiteral("等待开始");

    QString m_mode = QStringLiteral("serial");
    QStringList m_ports;
    QString m_portName;
    int     m_baudRate = 115200;
    QString m_esp32Address = QStringLiteral("192.168.4.1:8080");

    QStringList m_logs;
};

} // namespace jjcom::modules::ota

#endif
