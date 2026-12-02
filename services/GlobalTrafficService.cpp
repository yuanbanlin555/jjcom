#include "services/GlobalTrafficService.h"

#include <QMetaObject>

namespace jjcom::services {

GlobalTrafficService::GlobalTrafficService(QObject *parent)
    : QObject(parent)
{
}

void GlobalTrafficService::registerDriverKey(const QString &driverKey)
{
    if (m_subs.contains(driverKey))
        return;
    m_subs[driverKey];
    emit driverKeysChanged();
}

void GlobalTrafficService::unregisterDriverKey(const QString &driverKey)
{
    m_lastStates.remove(driverKey);
    if (m_subs.remove(driverKey) > 0)
        emit driverKeysChanged();
}

QStringList GlobalTrafficService::registeredDriverKeys() const
{
    return m_subs.keys();
}

QPair<int, QString> GlobalTrafficService::lastState(const QString &driverKey) const
{
    const auto it = m_lastStates.constFind(driverKey);
    if (it == m_lastStates.constEnd())
        return qMakePair(-1, QString());
    return it.value();
}

int GlobalTrafficService::subscribe(const QString &driverKey, SignalType type,
                                    QObject *receiver, const char *method)
{
    Subscription sub;
    sub.token = m_nextToken++;
    sub.receiver = receiver;
    sub.method = QMetaObject::normalizedSignature(method);
    sub.type = type;
    m_subs[driverKey].append(sub);
    return sub.token;
}

void GlobalTrafficService::unsubscribe(int token)
{
    for (auto it = m_subs.begin(); it != m_subs.end(); ++it) {
        auto &list = it.value();
        for (int i = 0; i < list.size(); ++i) {
            if (list.at(i).token == token) {
                list.removeAt(i);
                return;
            }
        }
    }
}

void GlobalTrafficService::publishBytes(const QString &driverKey, qint64 channelId,
                                        qint64 ringOffset, qint64 bytes, qint64 timestampMs)
{
    emit trafficBytes(driverKey, channelId, ringOffset, bytes, timestampMs);

    auto it = m_subs.find(driverKey);
    if (it == m_subs.end())
        return;
    const auto subs = it.value();
    for (const Subscription &sub : subs) {
        if (sub.type != SignalType::BytesAppended || !sub.receiver)
            continue;
        QMetaObject::invokeMethod(sub.receiver.data(), sub.method.constData(),
                                  Qt::QueuedConnection,
                                  Q_ARG(qint64, channelId),
                                  Q_ARG(qint64, ringOffset),
                                  Q_ARG(qint64, bytes),
                                  Q_ARG(qint64, timestampMs));
    }
}

void GlobalTrafficService::publishState(const QString &driverKey, jjcom::core::ConnectionState state,
                                        const QString &detail)
{
    m_lastStates.insert(driverKey, qMakePair(static_cast<int>(state), detail));
    emit trafficState(driverKey, static_cast<int>(state), detail);

    auto it = m_subs.find(driverKey);
    if (it == m_subs.end())
        return;
    const auto subs = it.value();
    for (const Subscription &sub : subs) {
        if (sub.type != SignalType::StateChanged || !sub.receiver)
            continue;
        QMetaObject::invokeMethod(sub.receiver.data(), sub.method.constData(),
                                  Qt::QueuedConnection,
                                  Q_ARG(int, static_cast<int>(state)),
                                  Q_ARG(QString, detail));
    }
}

void GlobalTrafficService::publishError(const QString &driverKey, const jjcom::core::CommunicationError &error)
{
    emit trafficError(driverKey, error);

    auto it = m_subs.find(driverKey);
    if (it == m_subs.end())
        return;
    const auto subs = it.value();
    for (const Subscription &sub : subs) {
        if (sub.type != SignalType::ErrorOccurred || !sub.receiver)
            continue;
        QMetaObject::invokeMethod(sub.receiver.data(), sub.method.constData(),
                                  Qt::QueuedConnection,
                                  Q_ARG(jjcom::core::CommunicationError, error));
    }
}

void GlobalTrafficService::publishBytesSent(const QString &driverKey, qint64 channelId, qint64 bytes)
{
    emit trafficBytesSent(driverKey, channelId, bytes);

    auto it = m_subs.find(driverKey);
    if (it == m_subs.end())
        return;
    const auto subs = it.value();
    for (const Subscription &sub : subs) {
        if (sub.type != SignalType::BytesSent || !sub.receiver)
            continue;
        QMetaObject::invokeMethod(sub.receiver.data(), sub.method.constData(),
                                  Qt::QueuedConnection,
                                  Q_ARG(qint64, channelId),
                                  Q_ARG(qint64, bytes));
    }
}

} // namespace jjcom::services
