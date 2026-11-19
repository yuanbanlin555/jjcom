#ifndef JJCOM_CORE_EVENTBUS_H
#define JJCOM_CORE_EVENTBUS_H

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QMultiHash>
#include <QPointer>

namespace jjcom::core {

/// 全局事件总线。收窄为"通知性质"事件专用，不承载业务数据。
/// 业务数据通过 GlobalTrafficService 强类型路由。
class EventBus : public QObject {
    Q_OBJECT
public:
    explicit EventBus(QObject *parent = nullptr);

    int  subscribe(const QString &topic, QObject *receiver, const char *method);
    void unsubscribe(int token);

    void publish(const QString &topic, const QVariantMap &payload = {});

private:
    struct Subscription {
        int token;
        QPointer<QObject> receiver;
        QByteArray method;
    };

    QMultiHash<QString, Subscription> m_subs;
    int m_nextToken = 1;
};

} // namespace jjcom::core

#endif
