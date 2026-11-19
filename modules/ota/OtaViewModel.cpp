#include "modules/ota/OtaViewModel.h"

#include "core/config/ConfigService.h"
#include "modules/serial/SerialDriver.h"

#include <QAbstractSocket>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QNetworkProxy>
#include <QTcpSocket>
#include <QTime>
#include <QTimer>

namespace jjcom::modules::ota {

// ===================== CRC32 表 (多项式 0xEDB88320) =====================
static const quint32 CRC32_TABLE[256] = {
    0x00000000, 0x77073096, 0xee0e612c, 0x990951ba, 0x076dc419, 0x706af48f, 0xe963a535, 0x9e6495a3,
    0x0edb8832, 0x79dcb8a4, 0xe0d5e91e, 0x97d2d988, 0x09b64c2b, 0x7eb17cbd, 0xe7b82d07, 0x90bf1d91,
    0x1db71064, 0x6ab020f2, 0xf3b97148, 0x84be41de, 0x1adad47d, 0x6ddde4eb, 0xf4d4b551, 0x83d385c7,
    0x136c9856, 0x646ba8c0, 0xfd62f97a, 0x8a65c9ec, 0x14015c4f, 0x63066cd9, 0xfa0f3d63, 0x8d080df5,
    0x3b6e20c8, 0x4c69105e, 0xd56041e4, 0xa2677172, 0x3c03e4d1, 0x4b04d447, 0xd20d85fd, 0xa50ab56b,
    0x35b5a8fa, 0x42b2986c, 0xdbbbc9d6, 0xacbcf940, 0x32d86ce3, 0x45df5c75, 0xdcd60dcf, 0xabd13d59,
    0x26d930ac, 0x51de003a, 0xc8d75180, 0xbfd06116, 0x21b4f4b5, 0x56b3c423, 0xcfba9599, 0xb8bda50f,
    0x2802b89e, 0x5f058808, 0xc60cd9b2, 0xb10be924, 0x2f6f7c87, 0x58684c11, 0xc1611dab, 0xb6662d3d,
    0x76dc4190, 0x01db7106, 0x98d220bc, 0xefd5102a, 0x71b18589, 0x06b6b51f, 0x9fbfe4a5, 0xe8b8d433,
    0x7807c9a2, 0x0f00f934, 0x9609a88e, 0xe10e9818, 0x7f6a0dbb, 0x086d3d2d, 0x91646c97, 0xe6635c01,
    0x6b6b51f4, 0x1c6c6162, 0x856530d8, 0xf262004e, 0x6c0695ed, 0x1b01a57b, 0x8208f4c1, 0xf50fc457,
    0x65b0d9c6, 0x12b7e950, 0x8bbeb8ea, 0xfcb9887c, 0x62dd1ddf, 0x15da2d49, 0x8cd37cf3, 0xfbd44c65,
    0x4db26158, 0x3ab551ce, 0xa3bc0074, 0xd4bb30e2, 0x4adfa541, 0x3dd895d7, 0xa4d1c46d, 0xd3d6f4fb,
    0x4369e96a, 0x346ed9fc, 0xad678846, 0xda60b8d0, 0x44042d73, 0x33031de5, 0xaa0a4c5f, 0xdd0d7cc9,
    0x5005713c, 0x270241aa, 0xbe0b1010, 0xc90c2086, 0x5768b525, 0x206f85b3, 0xb966d409, 0xce61e49f,
    0x5edef90e, 0x29d9c998, 0xb0d09822, 0xc7d7a8b4, 0x59b33d17, 0x2eb40d81, 0xb7bd5c3b, 0xc0ba6cad,
    0xedb88320, 0x9abfb3b6, 0x03b6e20c, 0x74b1d29a, 0xead54739, 0x9dd277af, 0x04db2615, 0x73dc1683,
    0xe3630b12, 0x94643b84, 0x0d6d6a3e, 0x7a6a5aa8, 0xe40ecf0b, 0x9309ff9d, 0x0a00ae27, 0x7d079eb1,
    0xf00f9344, 0x8708a3d2, 0x1e01f268, 0x6906c2fe, 0xf762575d, 0x806567cb, 0x196c3671, 0x6e6b06e7,
    0xfed41b76, 0x89d32be0, 0x10da7a5a, 0x67dd4acc, 0xf9b9df6f, 0x8ebeeff9, 0x17b7be43, 0x60b08ed5,
    0xd6d6a3e8, 0xa1d1937e, 0x38d8c2c4, 0x4fdff252, 0xd1bb67f1, 0xa6bc5767, 0x3fb506dd, 0x48b2364b,
    0xd80d2bda, 0xaf0a1b4c, 0x36034af6, 0x41047a60, 0xdf60efc3, 0xa867df55, 0x316e8eef, 0x4669be79,
    0xcb61b38c, 0xbc66831a, 0x256fd2a0, 0x5268e236, 0xcc0c7795, 0xbb0b4703, 0x220216b9, 0x5505262f,
    0xc5ba3bbe, 0xb2bd0b28, 0x2bb45a92, 0x5cb36a04, 0xc2d7ffa7, 0xb5d0cf31, 0x2cd99e8b, 0x5bdeae1d,
    0x9b64c2b0, 0xec63f226, 0x756aa39c, 0x026d930a, 0x9c0906a9, 0xeb0e363f, 0x72076785, 0x05005713,
    0x95bf4a82, 0xe2b87a14, 0x7bb12bae, 0x0cb61b38, 0x92d28e9b, 0xe5d5be0d, 0x7cdcefb7, 0x0bdbdf21,
    0x86d3d2d4, 0xf1d4e242, 0x68ddb3f8, 0x1fda836e, 0x81be16cd, 0xf6b9265b, 0x6fb077e1, 0x18b74777,
    0x88085ae6, 0xff0f6a70, 0x66063bca, 0x11010b5c, 0x8f659eff, 0xf862ae69, 0x616bffd3, 0x166ccf45,
    0xa00ae278, 0xd70dd2ee, 0x4e048354, 0x3903b3c2, 0xa7672661, 0xd06016f7, 0x4969474d, 0x3e6e77db,
    0xaed16a4a, 0xd9d65adc, 0x40df0b66, 0x37d83bf0, 0xa9bcae53, 0xdebb9ec5, 0x47b2cf7f, 0x30b5ffe9,
    0xbdbdf21c, 0xcabac28a, 0x53b39330, 0x24b4a3a6, 0xbad03605, 0xcdd70693, 0x54de5729, 0x23d967bf,
    0xb3667a2e, 0xc4614ab8, 0x5d681b02, 0x2a6f2b94, 0xb40bbe37, 0xc30c8ea1, 0x5a05df1b, 0x2d02ef8d
};

// ===================== ASCII 命令协议常量 =====================
static const quint8 ACK_OK  = 0x00;
static const quint8 ACK_ERR = 0x01;

static const int ACK_TIMEOUT_MS       = 8000;
static const int BEGIN_ACK_TIMEOUT_MS = 30000;
static const int END_ACK_TIMEOUT_MS   = 60000;
static const int TCP_CONNECT_TIMEOUT_MS = 5000;

static const int  BLOCK_SIZE = 1024;
static const char CMD_HEAD  = 'H';
static const char CMD_BEGIN = 'B';
static const char CMD_DATA  = 'D';
static const char CMD_END   = 'E';
static const char CMD_RESET = 'R';
static const char CMD_CANCEL = 'x';

// .ota 签名包格式（见 STM32 Bootloader ota_contract.h）
static const int     OTA_SIG_HEADER_LEN = 108;
static const quint32 OTA_SIG_MAGIC      = 0x4F544131U; // 'OTA1'
static const quint8  OTA_SIG_ALG_ECDSA  = 0x01;

OtaViewModel::OtaViewModel(jjcom::core::ConfigService *config, QObject *parent)
    : QObject(parent)
    , m_serial(std::make_unique<jjcom::modules::serial::SerialDriver>())
    , m_config(config)
    , m_ackTimer(new QTimer(this))
    , m_tcpSocket(new QTcpSocket(this))
{
    refreshPorts();

    m_ackTimer->setSingleShot(true);
    connect(m_ackTimer, &QTimer::timeout, this, &OtaViewModel::onAckTimeout);

    // WiFi TCP：OTA 自建 socket 连 ESP32，禁用系统代理，关闭 Nagle
    m_tcpSocket->setProxy(QNetworkProxy::NoProxy);
    m_tcpSocket->setSocketOption(QAbstractSocket::LowDelayOption, 1);
    m_tcpSocket->setSocketOption(QAbstractSocket::SendBufferSizeSocketOption, 8192);
    m_tcpSocket->setSocketOption(QAbstractSocket::ReceiveBufferSizeSocketOption, 8192);
    connect(m_tcpSocket, &QTcpSocket::connected, this, &OtaViewModel::onTcpConnected);
    connect(m_tcpSocket, &QTcpSocket::readyRead, this, &OtaViewModel::onTcpReadyRead);
    connect(m_tcpSocket, &QTcpSocket::disconnected, this, &OtaViewModel::onTcpDisconnected);
    connect(m_tcpSocket, &QTcpSocket::errorOccurred, this,
            [this](QAbstractSocket::SocketError error) { onTcpError(static_cast<int>(error)); });

    connect(m_serial.get(), &jjcom::core::ICommunicationDriver::dataReceived, this,
            [this](qint64, const QByteArray &data, qint64) { onSerialData(data); });
    connect(m_serial.get(), &jjcom::core::ICommunicationDriver::errorOccurred, this,
            [this](const jjcom::core::CommunicationError &error) {
                onSerialError(error.detail.isEmpty() ? error.message : error.detail);
            });

    // 恢复上次配置（对应原版 config.ini 的 OTA/last_file、OTA/esp32_ip）
    if (m_config) {
        const QString savedIp = m_config->moduleValue(QStringLiteral("ota"),
                                                      QStringLiteral("esp32_ip")).toString();
        if (!savedIp.isEmpty()) {
            m_esp32Address = savedIp;
            emit esp32AddressChanged();
        }
        const QString lastFile = m_config->moduleValue(QStringLiteral("ota"),
                                                       QStringLiteral("last_file")).toString();
        if (!lastFile.isEmpty() && QFileInfo::exists(lastFile))
            loadFile(lastFile);
    }
}

OtaViewModel::~OtaViewModel()
{
    m_ackTimer->stop();
    if (m_tcpSocket) {
        m_tcpSocket->abort();
        m_tcpSocket->close();
    }
    if (m_serial && m_serial->isConnected())
        m_serial->close();
}

// ===================== 属性 =====================

void OtaViewModel::setMode(const QString &mode)
{
    if (m_running)
        return;
    const QString normalized = (mode == QLatin1String("tcp")) ? QStringLiteral("tcp")
                                                              : QStringLiteral("serial");
    if (m_mode == normalized)
        return;
    m_mode = normalized;
    m_channel = (m_mode == QLatin1String("tcp")) ? Channel::Tcp : Channel::Serial;
    emit modeChanged();
}

void OtaViewModel::setPortName(const QString &name)
{
    if (m_portName == name)
        return;
    m_portName = name;
    emit portNameChanged();
}

void OtaViewModel::setBaudRate(int baud)
{
    if (baud <= 0 || m_baudRate == baud)
        return;
    m_baudRate = baud;
    emit baudRateChanged();
}

void OtaViewModel::setEsp32Address(const QString &address)
{
    const QString trimmed = address.trimmed();
    if (m_esp32Address == trimmed)
        return;
    m_esp32Address = trimmed;
    emit esp32AddressChanged();
}

void OtaViewModel::refreshPorts()
{
    const QStringList ports = jjcom::modules::serial::SerialDriver::availablePorts();
    if (ports != m_ports) {
        m_ports = ports;
        emit availablePortsChanged();
    }
    if (m_portName.isEmpty() || !m_ports.contains(m_portName))
        setPortName(m_ports.value(0));
}

// ===================== 文件加载 =====================

void OtaViewModel::selectFile(const QUrl &url)
{
    if (m_running)
        return;
    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    if (loadFile(path) && m_config) {
        m_config->setModuleValue(QStringLiteral("ota"), QStringLiteral("last_file"), path);
    }
}

bool OtaViewModel::loadFile(const QString &path)
{
    if (path.isEmpty())
        return false;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        appendLog(QStringLiteral("[ERR]"), QStringLiteral("无法打开文件: %1").arg(path));
        return false;
    }
    const QByteArray raw = file.readAll();
    file.close();

    if (raw.isEmpty()) {
        appendLog(QStringLiteral("[ERR]"), QStringLiteral("文件为空: %1").arg(path));
        return false;
    }

    // .ota 签名包：108 字节签名头 + 固件体；.bin 裸件整包上传
    if (raw.size() > OTA_SIG_HEADER_LEN) {
        const quint32 magic = (static_cast<quint32>(static_cast<quint8>(raw[0])) << 24)
                            | (static_cast<quint32>(static_cast<quint8>(raw[1])) << 16)
                            | (static_cast<quint32>(static_cast<quint8>(raw[2])) << 8)
                            |  static_cast<quint32>(static_cast<quint8>(raw[3]));
        if (magic == OTA_SIG_MAGIC && static_cast<quint8>(raw[5]) == OTA_SIG_ALG_ECDSA) {
            m_signedPackage = true;
            m_sigHeader = raw.left(OTA_SIG_HEADER_LEN);
            m_fileData = raw.mid(OTA_SIG_HEADER_LEN);
        } else {
            m_signedPackage = false;
            m_sigHeader.clear();
            m_fileData = raw;
        }
    } else {
        m_signedPackage = false;
        m_sigHeader.clear();
        m_fileData = raw;
    }

    m_filePath = path;
    m_fileName = QFileInfo(path).fileName();
    m_fileSize = m_fileData.size();
    m_crc32 = calcCrc32(m_fileData);
    m_crcText = QStringLiteral("0x")
                + QString::number(m_crc32, 16).rightJustified(8, QLatin1Char('0')).toUpper();

    setProgress(0, 0, m_fileSize);
    setStatus(QStringLiteral("固件已就绪"));
    appendLog(QStringLiteral("[OK]"),
              QStringLiteral("已选择文件: %1 (%2 bytes, CRC32=%3, %4)")
                  .arg(m_fileName)
                  .arg(m_fileSize)
                  .arg(m_crcText)
                  .arg(m_signedPackage ? QStringLiteral("已签名 .ota")
                                       : QStringLiteral("裸件 .bin")));
    emit fileInfoChanged();
    return true;
}

void OtaViewModel::clearLogs()
{
    if (m_logs.isEmpty())
        return;
    m_logs.clear();
    emit logsChanged();
}

// ===================== 启动 / 取消 =====================

void OtaViewModel::start()
{
    if (m_running)
        return;
    if (m_fileData.isEmpty()) {
        appendLog(QStringLiteral("[ERR]"), QStringLiteral("请先选择固件文件"));
        return;
    }

    m_cancelled = false;
    m_cancelPending = false;
    m_offset = 0;
    m_state = State::Idle;
    setProgress(0, 0, m_fileSize);
    setStatus(QStringLiteral("准备中…"));
    setRunning(true);

    // 与原版一致：裸件没有 'H' 签名头，App 侧会拒绝刷写
    if (!m_signedPackage) {
        appendLog(QStringLiteral("[INFO]"),
                  QStringLiteral("警告: 未检测到签名头。App 侧会因没有 'H' 头而拒绝刷写。"));
    }

    // 保存本次使用的地址与文件，下次启动自动恢复
    if (m_config) {
        m_config->setModuleValue(QStringLiteral("ota"), QStringLiteral("esp32_ip"), m_esp32Address);
        if (!m_filePath.isEmpty())
            m_config->setModuleValue(QStringLiteral("ota"), QStringLiteral("last_file"), m_filePath);
    }

    if (m_channel == Channel::Serial)
        startSerialUpgrade();
    else
        startTcpUpgrade();
}

void OtaViewModel::cancel()
{
    if (!m_running)
        return;

    m_cancelled = true;
    appendLog(QStringLiteral("[INFO]"), QStringLiteral("正在取消..."));

    if (frameInFlight()) {
        m_cancelPending = true;
        appendLog(QStringLiteral("[INFO]"), QStringLiteral("等待当前帧应答后发送取消命令..."));
        return;
    }

    m_ackTimer->stop();
    writeTransport(QByteArray(1, CMD_CANCEL));
    finishError(QStringLiteral("用户取消"), m_channel == Channel::Tcp);
}

void OtaViewModel::startSerialUpgrade()
{
    appendLog(QStringLiteral("[SEC]"), QStringLiteral("=== 串口 OTA 开始 ==="));
    appendLog(QStringLiteral("[INFO]"),
              QStringLiteral("总大小: %1 bytes, CRC32: %2").arg(m_fileSize).arg(m_crcText));

    if (!m_serial->isConnected()) {
        if (m_portName.isEmpty()) {
            finishError(QStringLiteral("请选择串口"));
            return;
        }

        jjcom::core::CommunicationConfig cfg;
        cfg.driverType = QStringLiteral("serial");
        cfg.params.insert(QStringLiteral("portName"), m_portName);
        cfg.params.insert(QStringLiteral("baudRate"), m_baudRate);
        cfg.params.insert(QStringLiteral("dataBits"), 8);
        cfg.params.insert(QStringLiteral("parity"), QStringLiteral("None"));
        cfg.params.insert(QStringLiteral("stopBits"), QStringLiteral("1"));
        cfg.params.insert(QStringLiteral("flowControl"), QStringLiteral("None"));

        QString reason;
        if (!m_serial->validateConfiguration(cfg, &reason)) {
            finishError(reason);
            return;
        }
        m_serial->setConfiguration(cfg);
        if (!m_serial->open()) {
            finishError(QStringLiteral("打开串口失败（详见日志）"));
            return;
        }
        appendLog(QStringLiteral("[OK]"), QStringLiteral("串口已打开: %1 @ %2").arg(m_portName).arg(m_baudRate));
    }

    setStatus(QStringLiteral("发送进入命令…"));
    appendLog(QStringLiteral("[TX]"), QStringLiteral("发送 'u' 命令让 Bootloader 进入升级模式..."));
    writeTransport(QByteArray(1, 'u'));

    QTimer::singleShot(300, this, [this]() {
        if (!m_running || m_cancelled)
            return;
        m_offset = 0;
        m_state = State::Idle;
        sendHead();
    });
}

void OtaViewModel::startTcpUpgrade()
{
    QString raw = m_esp32Address;
    raw.remove(QStringLiteral("http://"), Qt::CaseInsensitive);
    raw.remove(QStringLiteral("https://"), Qt::CaseInsensitive);

    QString host;
    quint16 port = 8080;
    const int colon = raw.lastIndexOf(QLatin1Char(':'));
    if (colon > 0) {
        host = raw.left(colon);
        bool ok = false;
        const quint16 parsed = raw.mid(colon + 1).toUShort(&ok);
        if (ok && parsed > 0)
            port = parsed;
    } else {
        host = raw;
    }

    if (host.isEmpty()) {
        finishError(QStringLiteral("请填写 ESP32 IP:port"));
        return;
    }

    appendLog(QStringLiteral("[SEC]"), QStringLiteral("=== WiFi TCP OTA 开始 ==="));
    appendLog(QStringLiteral("[INFO]"),
              QStringLiteral("总大小: %1 bytes, CRC32: %2").arg(m_fileSize).arg(m_crcText));
    appendLog(QStringLiteral("[TX]"), QStringLiteral("连接 ESP32 %1:%2 ...").arg(host).arg(port));

    m_tcpSocket->abort();
    m_tcpSocket->connectToHost(host, port);
    m_ackTimer->start(TCP_CONNECT_TIMEOUT_MS);
}

// ===================== 协议帧发送 =====================

void OtaViewModel::sendHead()
{
    if (!m_running || m_cancelled)
        return;

    if (m_signedPackage && m_sigHeader.size() == OTA_SIG_HEADER_LEN) {
        QByteArray frame;
        frame.append(CMD_HEAD);
        frame.append(m_sigHeader);
        appendLog(QStringLiteral("[TX]"),
                  QStringLiteral("发送签名头 'H' (%1 字节)").arg(m_sigHeader.size()));
        writeTransport(frame);
        m_state = State::WaitingHeadAck;
        setStatus(QStringLiteral("校验签名头…"));
        m_ackTimer->start(ACK_TIMEOUT_MS);
        return;
    }

    appendLog(QStringLiteral("[INFO]"),
              QStringLiteral("未检测到签名头，直接发 Begin（仅兼容，建议使用 .ota）"));
    sendBegin();
}

void OtaViewModel::sendBegin()
{
    if (!m_running || m_cancelled)
        return;

    QByteArray frame;
    frame.append(CMD_BEGIN);
    frame.append(packU32BE(static_cast<quint32>(m_fileSize)));
    frame.append(packU32BE(m_crc32));

    appendLog(QStringLiteral("[TX]"),
              QStringLiteral("发送 Begin (size=%1, crc=%2)").arg(m_fileSize).arg(m_crcText));
    writeTransport(frame);
    m_state = State::WaitingBeginAck;
    setStatus(QStringLiteral("擦除并备份固件…"));
    m_ackTimer->start(BEGIN_ACK_TIMEOUT_MS);
}

void OtaViewModel::sendDataBlock()
{
    if (!m_running || m_cancelled)
        return;

    const qint64 remaining = m_fileData.size() - m_offset;
    const int blockSize = static_cast<int>(qMin(static_cast<qint64>(BLOCK_SIZE), remaining));
    if (blockSize <= 0) {
        sendEnd();
        return;
    }

    QByteArray frame;
    frame.append(CMD_DATA);
    frame.append(packU32BE(static_cast<quint32>(m_offset)));
    frame.append(packU16BE(static_cast<quint16>(blockSize)));
    frame.append(m_fileData.mid(static_cast<int>(m_offset), blockSize));

    appendLog(QStringLiteral("[TX]"),
              QStringLiteral("发送 Data offset=%1 len=%2").arg(m_offset).arg(blockSize));
    writeTransport(frame);
    m_state = State::WaitingDataAck;
    setStatus(QStringLiteral("写入固件…"));
    m_ackTimer->start(ACK_TIMEOUT_MS);
}

void OtaViewModel::sendEnd()
{
    if (!m_running || m_cancelled)
        return;

    appendLog(QStringLiteral("[TX]"), QStringLiteral("发送 End（最终 CRC 校验）"));
    writeTransport(QByteArray(1, CMD_END));
    m_state = State::WaitingEndAck;
    setStatus(QStringLiteral("STM32 校验/验签中（可能数十秒）…"));
    appendLog(QStringLiteral("[INFO]"),
              QStringLiteral("等待 STM32 复核 + 验签（可能需数十秒）..."));
    m_ackTimer->start(END_ACK_TIMEOUT_MS);
}

void OtaViewModel::sendReset()
{
    appendLog(QStringLiteral("[TX]"), QStringLiteral("发送 Reset（Bootloader 跳转到 Application）"));
    writeTransport(QByteArray(1, CMD_RESET));
    finishSuccess();
}

// ===================== ACK 状态机 =====================

void OtaViewModel::handleByte(quint8 byte)
{
    if (m_state != State::WaitingHeadAck && m_state != State::WaitingBeginAck
        && m_state != State::WaitingDataAck && m_state != State::WaitingEndAck) {
        return;
    }

    if (byte == ACK_OK) {
        m_ackTimer->stop();
        ackOk();
    } else if (byte == ACK_ERR) {
        m_ackTimer->stop();
        ackError();
    }
    // 其它字节是 Bootloader 的 printf 文本：忽略且不碰 m_ackTimer
}

void OtaViewModel::ackOk()
{
    switch (m_state) {
    case State::WaitingHeadAck:
        appendLog(QStringLiteral("[RX]"), QStringLiteral("签名头 ACK: 校验通过，开始发 Begin"));
        sendBegin();
        break;

    case State::WaitingBeginAck:
        appendLog(QStringLiteral("[RX]"), QStringLiteral("Begin ACK: 备份+擦除完成，开始发数据"));
        setProgress(0, 0, m_fileSize);
        if (m_cancelPending) {
            sendCancelAndFinish();
            break;
        }
        sendDataBlock();
        break;

    case State::WaitingDataAck: {
        const int sent = static_cast<int>(qMin(static_cast<qint64>(BLOCK_SIZE),
                                                static_cast<qint64>(m_fileData.size()) - m_offset));
        m_offset += sent;
        const int percent = m_fileSize > 0
                                ? static_cast<int>(m_offset * 100 / m_fileSize)
                                : 0;
        setProgress(percent, m_offset, m_fileSize);
        appendLog(QStringLiteral("[RX]"),
                  QStringLiteral("Data ACK: %1 / %2 (%3%)").arg(m_offset).arg(m_fileSize).arg(percent));

        if (m_cancelPending) {
            sendCancelAndFinish();
            break;
        }

        if (m_offset >= m_fileSize)
            sendEnd();
        else
            sendDataBlock();
        break;
    }

    case State::WaitingEndAck:
        appendLog(QStringLiteral("[OK]"), QStringLiteral("End ACK: CRC 校验通过"));
        if (m_cancelPending) {
            sendCancelAndFinish();
            break;
        }
        sendReset();
        break;

    default:
        break;
    }
}

void OtaViewModel::ackError()
{
    if (m_cancelPending) {
        sendCancelAndFinish();
        return;
    }
    appendLog(QStringLiteral("[RX]"), QStringLiteral("Bootloader 返回错误 (0x01)"));
    finishError(QStringLiteral("Bootloader 拒绝"));
}

void OtaViewModel::sendCancelAndFinish()
{
    m_cancelPending = false;
    appendLog(QStringLiteral("[TX]"), QStringLiteral("发送取消命令 'x'"));
    writeTransport(QByteArray(1, CMD_CANCEL));
    finishError(QStringLiteral("用户取消"), m_channel == Channel::Tcp);
}

// ===================== 收尾 =====================

void OtaViewModel::finishError(const QString &reason, bool delayTcpClose)
{
    m_ackTimer->stop();
    m_cancelPending = false;
    m_state = State::Error;

    setStatus(QStringLiteral("失败：%1").arg(reason));
    appendLog(QStringLiteral("[ERR]"), QStringLiteral("升级失败：%1").arg(reason));
    setRunning(false);

    if (delayTcpClose && m_tcpSocket->state() == QAbstractSocket::ConnectedState) {
        m_tcpSocket->flush();
        QTimer::singleShot(300, this, [this]() { hardCloseTcp(); });
    } else {
        hardCloseTcp();
    }
    closeSerial();
}

void OtaViewModel::finishSuccess()
{
    m_ackTimer->stop();
    m_state = State::Done;

    setStatus(QStringLiteral("升级完成"));
    appendLog(QStringLiteral("[OK]"), QStringLiteral("升级完成！Bootloader 已跳转到 Application"));
    setProgress(100, m_fileSize, m_fileSize);
    setRunning(false);

    if (m_tcpSocket->state() == QAbstractSocket::ConnectedState) {
        m_tcpSocket->flush();
        m_tcpSocket->waitForBytesWritten(200);
    }
    hardCloseTcp();
    closeSerial();
}

void OtaViewModel::onAckTimeout()
{
    if (m_channel == Channel::Tcp && !m_tcpSocket->isOpen()) {
        appendLog(QStringLiteral("[ERR]"), QStringLiteral("TCP 连接超时，检查 IP 和端口"));
        finishError(QStringLiteral("连接 ESP32 超时（检查 IP 和端口）"));
        return;
    }

    if (m_cancelPending) {
        appendLog(QStringLiteral("[ERR]"), QStringLiteral("取消：在途帧无应答，直接断开"));
        finishError(QStringLiteral("用户取消"));
        return;
    }

    // 失败前尽力通知 STM32 退出升级会话
    writeTransport(QByteArray(1, CMD_CANCEL));
    if (m_channel == Channel::Tcp && m_tcpSocket->state() == QAbstractSocket::ConnectedState) {
        m_tcpSocket->waitForBytesWritten(200);
        appendLog(QStringLiteral("[TX]"), QStringLiteral("已发送中止命令 'x' 通知 STM32 退出升级"));
    }

    finishError(QStringLiteral("等待 STM32 应答超时"));
}

// ===================== 通道回调 =====================

void OtaViewModel::onSerialData(const QByteArray &data)
{
    if (!m_running || m_channel != Channel::Serial)
        return;
    for (int i = 0; i < data.size(); ++i)
        handleByte(static_cast<quint8>(data.at(i)));
}

void OtaViewModel::onSerialError(const QString &message)
{
    appendLog(QStringLiteral("[ERR]"), QStringLiteral("串口错误：%1").arg(message));
}

void OtaViewModel::onTcpConnected()
{
    m_ackTimer->stop();
    appendLog(QStringLiteral("[RX]"), QStringLiteral("TCP 已连接，开始升级（ASCII 协议透传）"));
    appendLog(QStringLiteral("[TX]"), QStringLiteral("发送 'u' 命令让 Bootloader 进入升级模式..."));
    writeTransport(QByteArray(1, 'u'));

    QTimer::singleShot(300, this, [this]() {
        if (!m_running || m_cancelled)
            return;
        m_offset = 0;
        m_state = State::Idle;
        sendHead();
    });
}

void OtaViewModel::onTcpReadyRead()
{
    const QByteArray data = m_tcpSocket->readAll();
    if (!m_running || m_channel != Channel::Tcp)
        return;
    for (int i = 0; i < data.size(); ++i)
        handleByte(static_cast<quint8>(data.at(i)));
}

void OtaViewModel::onTcpDisconnected()
{
    if (!m_running)
        return;
    m_ackTimer->stop();
    if (m_channel == Channel::Tcp && m_state != State::Done)
        finishError(QStringLiteral("TCP 连接断开（ESP32 或 STM32 重启了）"));
}

void OtaViewModel::onTcpError(int socketError)
{
    Q_UNUSED(socketError);
    if (!m_running)
        return;
    finishError(QStringLiteral("TCP 错误：%1")
                    .arg(m_tcpSocket ? m_tcpSocket->errorString() : QStringLiteral("unknown")));
}

// ===================== 底层工具 =====================

void OtaViewModel::writeTransport(const QByteArray &data)
{
    if (m_channel == Channel::Tcp) {
        if (m_tcpSocket->state() == QAbstractSocket::ConnectedState)
            m_tcpSocket->write(data);
    } else if (m_serial && m_serial->isConnected()) {
        m_serial->sendData(0, data);
    }
}

void OtaViewModel::closeSerial()
{
    if (m_serial && m_serial->isConnected())
        m_serial->close();
}

void OtaViewModel::hardCloseTcp()
{
    if (m_tcpSocket && m_tcpSocket->state() != QAbstractSocket::UnconnectedState) {
        m_tcpSocket->abort();
        m_tcpSocket->close();
    }
}

bool OtaViewModel::frameInFlight() const
{
    return m_state == State::WaitingHeadAck || m_state == State::WaitingBeginAck
        || m_state == State::WaitingDataAck || m_state == State::WaitingEndAck;
}

QByteArray OtaViewModel::packU32BE(quint32 value)
{
    QByteArray result;
    result.append(static_cast<char>((value >> 24) & 0xFF));
    result.append(static_cast<char>((value >> 16) & 0xFF));
    result.append(static_cast<char>((value >> 8) & 0xFF));
    result.append(static_cast<char>(value & 0xFF));
    return result;
}

QByteArray OtaViewModel::packU16BE(quint16 value)
{
    QByteArray result;
    result.append(static_cast<char>((value >> 8) & 0xFF));
    result.append(static_cast<char>(value & 0xFF));
    return result;
}

quint32 OtaViewModel::calcCrc32(const QByteArray &data)
{
    quint32 crc = 0xFFFFFFFF;
    for (int i = 0; i < data.size(); ++i)
        crc = (crc >> 8) ^ CRC32_TABLE[(crc ^ static_cast<quint8>(data.at(i))) & 0xFF];
    return crc ^ 0xFFFFFFFF;
}

void OtaViewModel::setRunning(bool running)
{
    if (m_running == running)
        return;
    m_running = running;
    emit runningChanged();
}

void OtaViewModel::setProgress(int percent, qint64 sent, qint64 total)
{
    m_progress = qBound(0, percent, 100);
    m_progressDetail = QStringLiteral("%1 / %2 bytes").arg(sent).arg(total);
    emit progressChanged();
}

void OtaViewModel::setStatus(const QString &text)
{
    if (m_statusText == text)
        return;
    m_statusText = text;
    emit statusTextChanged();
}

void OtaViewModel::appendLog(const QString &level, const QString &message)
{
    const QString line = QStringLiteral("%1 %2 %3")
                             .arg(level,
                                  QTime::currentTime().toString(QStringLiteral("hh:mm:ss")),
                                  message);
    m_logs.append(line);
    if (m_logs.size() > 1000)
        m_logs.remove(0, m_logs.size() - 1000);
    emit logsChanged();
}

} // namespace jjcom::modules::ota
