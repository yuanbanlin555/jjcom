#include "app/AppRouter.h"
#include "core/module/ModuleRegistry.h"
#include "core/module/ModuleListModel.h"
#include "core/module/IModule.h"
#include "core/logger/Logger.h"

namespace jjcom::app {

AppRouter::AppRouter(jjcom::core::ModuleRegistry *registry, QObject *parent)
    : QObject(parent)
    , m_registry(registry)
{
}

jjcom::core::ModuleListModel *AppRouter::navigation() const
{
    return m_registry ? m_registry->navigationModel() : nullptr;
}

void AppRouter::openModule(const QString &moduleId)
{
    if (moduleId.isEmpty() || moduleId == m_currentModuleId)
        return;
    auto *mod = m_registry ? m_registry->findModule(moduleId) : nullptr;
    if (!mod) {
        jjcom::core::Logger::instance().warning(QStringLiteral("router"),
                                                QStringLiteral("未知模块: %1").arg(moduleId));
        return;
    }
    m_currentModuleId = moduleId;
    m_currentTitle = mod->displayName();
    m_pageSource = mod->pageSource();
    emit currentModuleIdChanged(moduleId);
    emit currentTitleChanged(m_currentTitle);
    emit pageSourceChanged(m_pageSource);
    jjcom::core::Logger::instance().info(QStringLiteral("router"),
                                          QStringLiteral("切换到模块: %1").arg(moduleId));
}

void AppRouter::setCurrentSessionKey(const QString &sessionKey)
{
    if (m_currentSessionKey == sessionKey)
        return;
    m_currentSessionKey = sessionKey;
    emit currentSessionKeyChanged(sessionKey);
}

} // namespace jjcom::app
