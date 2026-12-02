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
///
/// 这是一个"协议状态机"式 ViewModel：不是一问一答的函数调用，而是
///   发命令 -> 等 ACK -> 发下一段 ... 靠 m_state 驱动。
/// 所以它内部既有 QTimer（ACK 超时）也有两种传输（串口 / ESP32 的 TCP 透传），
/// 而两条通道上的 0x06/0x15 之类 ACK 处理逻辑是共用的（handleByte）。
class OtaViewModel : public QObject {
    Q_OBJECT

    // ---- 通道与连接 ----
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY modeChanged)   // "serial" / "tcp"
    Q_PROPERTY(QStringList availablePorts READ availablePorts NOTIFY availablePortsChanged)
    Q_PROPERTY(QString portName READ portName WRITE setPortName NOTIFY portNameChanged)
    Q_PROPERTY(int baudRate READ baudRate WRITE setBaudRate NOTIFY baudRateChanged)
    Q_PROPERTY(QString esp32Address READ esp32Address WRITE setEsp32Address NOTIFY esp32AddressChanged)
    // esp32Address 是 "ip:端口" 一个字符串，不是分开两个属性

    // ---- 固件文件信息（全部共用一个 fileInfoChanged：选完文件一次性全变）----
    Q_PROPERTY(QString filePath READ filePath NOTIFY fileInfoChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY fileInfoChanged)
    Q_PROPERTY(qint64 fileSize READ fileSize NOTIFY fileInfoChanged)
    Q_PROPERTY(QString crcText READ crcText NOTIFY fileInfoChanged)
    Q_PROPERTY(bool signedPackage READ signedPackage NOTIFY fileInfoChanged)   // .ota 还是 .bin
    Q_PROPERTY(bool hasFile READ hasFile NOTIFY fileInfoChanged)

    // ---- 进度与状态 ----
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)               // 烧录中（按钮互斥用）
    Q_PROPERTY(int progress READ progress NOTIFY progressChanged)              // 0~100
    Q_PROPERTY(QString progressDetail READ progressDetail NOTIFY progressChanged)  // "12345 / 98304 bytes"
    // 两者共用一个信号：进度百分比和明细总是同时变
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
    enum class Channel { Serial, Tcp };   // 当前走哪条传输
    enum class State {
        Idle,             // 未开始
        WaitingHeadAck,   // 已发 'u'/'H'，等 ACK
        WaitingBeginAck,  // 已发 'B'（开始），等 ACK
        WaitingDataAck,   // 已发一块数据（'D'），等 ACK
        WaitingEndAck,    // 已发 'E'（结束），等 ACK
        Done,             // 收到 'R' 的 ACK，成功
        Error             // 超时/校验失败/用户取消
    };
    // 状态机的核心：同一时刻只会等一种 ACK，收到就直接推进到下一步，
    // 超时由 m_ackTimer 触发 finishError()。

    bool loadFile(const QString &path);   // 读文件、识别 .ota 签名头（108 字节）、算 CRC32

    void startSerialUpgrade();   // 建独立串口（不复用串口页的端口）后进状态机
    void startTcpUpgrade();      // 连 ESP32 后进状态机

    void sendHead();     // 'u' + 签名头
    void sendBegin();    // 'H' / 'B' 开始
    void sendDataBlock();// 'D' + 一块数据
    void sendEnd();      // 'E'
    void sendReset();    // 'R' 跳转运行

    void handleByte(quint8 byte);   // 唯一的 ACK 入口：两条通道都调它，保证行为一致
    void ackOk();                   // 收到 0x06
    void ackError();                // 收到 0x15
    void sendCancelAndFinish();     // 发 'x' 中止后收尾
    void finishError(const QString &reason, bool delayTcpClose = false);
    // delayTcpClose：TCP 模式下不能立刻断 socket，否则模块还没读到 'x'，
    // 所以要等一小会儿再关（这个参数就是为它准备的）
    void finishSuccess();
    void onAckTimeout();            // ACK 超时 -> 失败

    void onSerialData(const QByteArray &data);   // 串口 raw 字节 -> handleByte
    void onSerialError(const QString &message);
    void onTcpConnected();
    void onTcpReadyRead();          // TCP 收到 -> handleByte
    void onTcpDisconnected();
    void onTcpError(int socketError);

    void writeTransport(const QByteArray &data);   // 按 m_channel 分发到串口或 socket
    void closeSerial();
    void hardCloseTcp();
    bool frameInFlight() const;    // 是否还有命令在等 ACK（判断能否安全取消）

    void setRunning(bool running);
    void setProgress(int percent, qint64 sent, qint64 total);
    void setStatus(const QString &text);
    void appendLog(const QString &level, const QString &message);   // level 决定界面上的颜色分类

    static QByteArray packU32BE(quint32 value);   // 大端打包：协议固定大端，跟主机字节序无关
    static QByteArray packU16BE(quint16 value);
    static quint32 calcCrc32(const QByteArray &data);

    std::unique_ptr<jjcom::modules::serial::SerialDriver> m_serial;   // OTA 自己的串口，不与串口页共用
    jjcom::core::ConfigService *m_config = nullptr;
    QTimer     *m_ackTimer = nullptr;   // ACK 超时定时器，每次发命令都要 restart
    QTcpSocket *m_tcpSocket = nullptr;  // ESP32 通道，按需创建

    Channel m_channel = Channel::Serial;
    State   m_state = State::Idle;

    QByteArray m_fileData;   // 固件体（已剥离 108 字节签名头）
    QByteArray m_sigHeader;  // .ota 签名头（.bin 时为空）
    QString    m_filePath;
    QString    m_fileName;
    qint64     m_fileSize = 0;    // 整个文件的字节数（含签名头），界面显示用这个
    quint32    m_crc32 = 0;
    QString    m_crcText;         // "0x1A2B3C4D" 形式
    bool       m_signedPackage = false;

    qint64  m_offset = 0;         // 已发送到固件体的第几字节，分块发送靠它推进
    bool    m_cancelled = false;  // 用户点了取消
    bool    m_cancelPending = false;  // 已发出 'x' 但还没收尾（等待模块回应）
    bool    m_running = false;
    int     m_progress = 0;
    QString m_progressDetail = QStringLiteral("0 / 0 bytes");
    QString m_statusText = QStringLiteral("等待开始");

    QString m_mode = QStringLiteral("serial");
    QStringList m_ports;
    QString m_portName;
    int     m_baudRate = 115200;   // Bootloader 一般 115200，跟惯导的 921600 不同
    QString m_esp32Address = QStringLiteral("192.168.4.1:8080");   // ESP32 默认热点地址

    QStringList m_logs;   // 升级日志，每条带 [TX]/[RX]/[OK]/[ERR]/[SEC] 前缀
};

} // namespace jjcom::modules::ota

#endif
