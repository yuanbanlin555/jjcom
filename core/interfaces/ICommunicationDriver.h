#ifndef JJCOM_CORE_ICOMMUNICATIONDRIVER_H
#define JJCOM_CORE_ICOMMUNICATIONDRIVER_H

#include <QObject>
#include <QByteArray>
#include <QString>
#include <QVariantMap>
#include <QList>

class QThread;

namespace jjcom::core {

enum class ConnectionState {
    Disconnected,
    Connecting,
    Connected,
    Disconnecting,
    Error
};

struct CommunicationConfig {
    QString     driverType;   // "serial" / "tcp_client" / ...
    QVariantMap params;       // 驱动私有参数
};

struct CommunicationError {
    int     code = 0;
    QString message;          // 面向用户的中文提示
    QString detail;           // 原始错误信息（日志用）
    QString source;           // 驱动类型
};

class ICommunicationDriver : public QObject {
    Q_OBJECT
public:
    explicit ICommunicationDriver(QObject *parent = nullptr) : QObject(parent) {}
    ~ICommunicationDriver() override = default;

    virtual QString driverType() const = 0;

    virtual bool validateConfiguration(const CommunicationConfig &cfg, QString *reason) const = 0;
    virtual bool setConfiguration(const CommunicationConfig &cfg) = 0;
    virtual CommunicationConfig configuration() const = 0;

    /// open() 返回 true 仅表示操作成功发起；是否真正可用以 stateChanged(Connected) 为准。
    virtual bool open() = 0;
    virtual void close() = 0;
    virtual bool isConnected() const = 0;
    virtual ConnectionState state() const = 0;

    /// 返回驱动接受写入的字节数；< 0 表示失败。
    virtual qint64 sendData(qint64 channelId, const QByteArray &payload) = 0;

    virtual QList<qint64> channels() const = 0;
    virtual QString channelName(qint64 channelId) const = 0;

    virtual QStringList supportedOptions() const = 0;
    virtual bool setOption(const QString &key, const QVariant &value) = 0;
    virtual QVariant option(const QString &key) const = 0;

    /// 将驱动迁移到指定线程；必须在 open() 之前调用。
    /// 默认实现直接 QObject::moveToThread。
    virtual bool bindToThread(QThread *target) {
        if (target) moveToThread(target);
        return true;
    }
    virtual QThread *boundThread() const { return thread(); }

signals:
    void stateChanged(jjcom::core::ConnectionState state, const QString &detail);
    void dataReceived(qint64 channelId, const QByteArray &data, qint64 timestampMs);
    void bytesWritten(qint64 channelId, qint64 bytes);
    void errorOccurred(const jjcom::core::CommunicationError &error);
    void channelAdded(qint64 channelId, const QString &name);
    void channelRemoved(qint64 channelId);
};

} // namespace jjcom::core

Q_DECLARE_INTERFACE(jjcom::core::ICommunicationDriver,
                    "jjcom.core.ICommunicationDriver/1.0")

Q_DECLARE_METATYPE(jjcom::core::ConnectionState)
Q_DECLARE_METATYPE(jjcom::core::CommunicationError)

#endif
