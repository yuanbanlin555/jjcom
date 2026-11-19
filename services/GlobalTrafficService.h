#ifndef JJCOM_SERVICES_GLOBALTRAFFICSERVICE_H
#define JJCOM_SERVICES_GLOBALTRAFFICSERVICE_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QHash>
#include <QPointer>
#include <QByteArray>

#include "core/interfaces/ICommunicationDriver.h"

namespace jjcom::services {

/// 跨模块业务数据总线。按 driverKey 真实路由，订阅者不会收到无关数据。
/// 所有 publish 由 Controller 在 RingBuffer.append 成功后调用。
class GlobalTrafficService : public QObject {
    Q_OBJECT
public:
    enum class SignalType {
        BytesAppended,
        StateChanged,
        ErrorOccurred,
        BytesSent
    };

    explicit GlobalTrafficService(QObject *parent = nullptr);

    void registerDriverKey(const QString &driverKey);
    void unregisterDriverKey(const QString &driverKey);
    QStringList registeredDriverKeys() const;

    /// 订阅指定 driverKey 的指定信号类型。返回 token。
    int  subscribe(const QString &driverKey, SignalType type,
                   QObject *receiver, const char *method);
    void unsubscribe(int token);

    // ---- Controller 调用入口 ----
    void publishBytes(const QString &driverKey, qint64 channelId,
                      qint64 ringOffset, qint64 bytes, qint64 timestampMs);
    void publishState(const QString &driverKey, jjcom::core::ConnectionState state,
                      const QString &detail = QString());
    void publishError(const QString &driverKey, const jjcom::core::CommunicationError &error);
    void publishBytesSent(const QString &driverKey, qint64 channelId, qint64 bytes);

signals:
    /// 可用 driverKey 列表变化（模块创建/销毁会话时触发）
    void driverKeysChanged();

    /// 服务级广播：带 driverKey，供监控页等跨模块消费者直接连接，无需逐一订阅。
    void trafficBytes(const QString &driverKey, qint64 channelId, qint64 ringOffset,
                      qint64 bytes, qint64 timestampMs);
    void trafficState(const QString &driverKey, int state, const QString &detail);
    void trafficBytesSent(const QString &driverKey, qint64 channelId, qint64 bytes);
    void trafficError(const QString &driverKey, const jjcom::core::CommunicationError &error);

private:
    struct Subscription {
        int token = 0;
        QPointer<QObject> receiver;
        QByteArray method;
        SignalType type = SignalType::BytesAppended;
    };

    QHash<QString, QList<Subscription>> m_subs;  // driverKey -> subs
    int m_nextToken = 1;
};

} // namespace jjcom::services

#endif
