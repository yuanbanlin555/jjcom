#include "services/SessionRegistry.h"

#include "core/logger/Logger.h"

namespace jjcom::services {

SessionRegistry::SessionRegistry(QObject *parent)
    : QObject(parent)
{
}

QString SessionRegistry::createSession(const QString &moduleId)
{
    int index = 0;
    QString key = QStringLiteral("%1#%2").arg(moduleId).arg(index);
    while (m_sessions.contains(key)) {
        ++index;
        key = QStringLiteral("%1#%2").arg(moduleId).arg(index);
    }
    m_sessions.append(key);
    jjcom::core::Logger::instance().info(QStringLiteral("session"),
                            QStringLiteral("创建会话: %1").arg(key));
    emit sessionCreated(key);
    return key;
}

void SessionRegistry::destroySession(const QString &sessionKey)
{
    if (!m_sessions.removeOne(sessionKey))
        return;
    m_viewModels.remove(sessionKey);
    jjcom::core::Logger::instance().info(QStringLiteral("session"),
                            QStringLiteral("销毁会话: %1").arg(sessionKey));
    emit sessionDestroyed(sessionKey);
}

void SessionRegistry::registerViewModel(const QString &sessionKey, QObject *viewModel)
{
    if (sessionKey.isEmpty() || !viewModel)
        return;
    m_viewModels.insert(sessionKey, viewModel);
}

QObject *SessionRegistry::viewModel(const QString &sessionKey) const
{
    return m_viewModels.value(sessionKey).data();
}

} // namespace jjcom::services
