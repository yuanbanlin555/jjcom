#include "modules/serial/SerialSessionManager.h"

#include "modules/serial/SerialViewModel.h"
#include "services/GlobalTrafficService.h"
#include "services/SessionRegistry.h"
#include "app/AppRouter.h"
#include "core/logger/Logger.h"

#include <QVariantMap>

namespace jjcom::modules::serial {

SerialSessionManager::SerialSessionManager(jjcom::services::GlobalTrafficService *traffic,
                                           jjcom::core::ConfigService *config,
                                           jjcom::services::SessionRegistry *sessions,
                                           jjcom::app::AppRouter *router,
                                           QObject *parent)
    : QObject(parent)
    , m_traffic(traffic)
    , m_config(config)
    , m_registry(sessions)
    , m_router(router)
{
    createSession();
}

SerialSessionManager::~SerialSessionManager()
{
    if (m_registry) {
        for (const auto &vm : m_viewModels) {
            if (vm)
                m_registry->destroySession(vm->sessionKey());
        }
    }
    m_viewModels.clear();
}

SerialViewModel *SerialSessionManager::vmAt(int index) const
{
    if (index < 0 || index >= static_cast<int>(m_viewModels.size()))
        return nullptr;
    return m_viewModels.at(static_cast<size_t>(index)).get();
}

QObject *SerialSessionManager::activeViewModel() const
{
    return vmAt(m_currentIndex);
}

QString SerialSessionManager::activeKey() const
{
    const SerialViewModel *vm = vmAt(m_currentIndex);
    return vm ? vm->sessionKey() : QString();
}

void SerialSessionManager::createSession()
{
    const QString key = m_registry ? m_registry->createSession(QStringLiteral("serial"))
                                   : QStringLiteral("serial#%1").arg(m_titleSeq);

    auto vm = std::make_unique<SerialViewModel>(m_traffic, m_config, key, this);
    if (m_registry)
        m_registry->registerViewModel(key, vm.get());

    m_viewModels.push_back(std::move(vm));
    m_titles.append(QStringLiteral("串口 %1").arg(++m_titleSeq));

    rebuildSessionList();
    setCurrentIndexInternal(static_cast<int>(m_viewModels.size()) - 1);
}

void SerialSessionManager::closeSession(int index)
{
    if (index < 0 || index >= static_cast<int>(m_viewModels.size()))
        return;

    const int oldCurrent = m_currentIndex;
    SerialViewModel *vm = vmAt(index);
    const QString key = vm ? vm->sessionKey() : QString();

    m_viewModels.erase(m_viewModels.begin() + index);
    m_titles.removeAt(index);
    if (m_registry && !key.isEmpty())
        m_registry->destroySession(key);

    rebuildSessionList();

    if (m_viewModels.empty()) {
        m_currentIndex = -1;
        emit currentIndexChanged();
        emit activeViewModelChanged();
        createSession();
        return;
    }

    int newIndex = index;
    if (oldCurrent > index)
        newIndex = oldCurrent - 1;
    else if (oldCurrent != index)
        newIndex = oldCurrent;
    if (newIndex >= static_cast<int>(m_viewModels.size()))
        newIndex = static_cast<int>(m_viewModels.size()) - 1;

    m_currentIndex = newIndex;
    if (m_router)
        m_router->setCurrentSessionKey(activeKey());
    emit currentIndexChanged();
    emit activeViewModelChanged();
}

void SerialSessionManager::setCurrentIndex(int index)
{
    setCurrentIndexInternal(index);
}

void SerialSessionManager::renameSession(int index, const QString &title)
{
    if (index < 0 || index >= static_cast<int>(m_titles.size()))
        return;
    const QString trimmed = title.trimmed();
    if (trimmed.isEmpty() || trimmed == m_titles.at(index))
        return;
    m_titles[index] = trimmed;
    jjcom::core::Logger::instance().info(
        QStringLiteral("session"),
        QStringLiteral("重命名会话 %1 -> %2")
            .arg(m_viewModels.at(static_cast<size_t>(index))->sessionKey(), trimmed));
    rebuildSessionList();
}

void SerialSessionManager::setCurrentIndexInternal(int index)
{
    if (index < 0 || index >= static_cast<int>(m_viewModels.size())) {
        if (m_currentIndex == -1)
            return;
        m_currentIndex = -1;
        emit currentIndexChanged();
        emit activeViewModelChanged();
        return;
    }
    if (m_currentIndex == index)
        return;

    m_currentIndex = index;
    if (m_router)
        m_router->setCurrentSessionKey(activeKey());
    jjcom::core::Logger::instance().info(
        QStringLiteral("session"),
        QStringLiteral("切换会话: %1").arg(m_titles.value(index)));
    emit currentIndexChanged();
    emit activeViewModelChanged();
}

void SerialSessionManager::rebuildSessionList()
{
    m_sessions.clear();
    for (int i = 0; i < static_cast<int>(m_viewModels.size()); ++i) {
        QVariantMap row;
        row.insert(QStringLiteral("key"), m_viewModels.at(static_cast<size_t>(i))->sessionKey());
        row.insert(QStringLiteral("title"), m_titles.value(i));
        row.insert(QStringLiteral("index"), i);
        m_sessions.append(row);
    }
    emit sessionsChanged();
}

} // namespace jjcom::modules::serial
