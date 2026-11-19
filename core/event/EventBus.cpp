#include "core/event/EventBus.h"

#include <QMetaMethod>
#include <QMetaObject>

namespace jjcom::core {

EventBus::EventBus(QObject *parent)
    : QObject(parent)
{
}

int EventBus::subscribe(const QString &topic, QObject *receiver, const char *method)
{
    Subscription sub;
    sub.token = m_nextToken++;
    sub.receiver = receiver;
    sub.method = QMetaObject::normalizedSignature(method);
    m_subs.insert(topic, sub);
    return sub.token;
}

void EventBus::unsubscribe(int token)
{
    for (auto it = m_subs.begin(); it != m_subs.end(); ++it) {
        if (it.value().token == token) {
            it = m_subs.erase(it);
            return;
        }
    }
}

void EventBus::publish(const QString &topic, const QVariantMap &payload)
{
    const auto subs = m_subs.values(topic);
    for (const Subscription &sub : subs) {
        if (!sub.receiver)
            continue;
        QMetaObject::invokeMethod(sub.receiver.data(), sub.method.constData(),
                                  Qt::QueuedConnection,
                                  Q_ARG(QVariantMap, payload));
    }
}

} // namespace jjcom::core
