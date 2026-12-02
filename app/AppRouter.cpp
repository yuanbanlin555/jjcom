#include "app/AppRouter.h"
#include "core/module/ModuleRegistry.h"
#include "core/module/ModuleListModel.h"
#include "core/module/IModule.h"
#include "core/logger/Logger.h"

namespace jjcom::app {

AppRouter::AppRouter(jjcom::core::ModuleRegistry *registry, QObject *parent)
    : QObject(parent)
    , m_registry(registry)     // 只存指针，不接管所有权（registry 归 AppInitializer）
{
}

jjcom::core::ModuleListModel *AppRouter::navigation() const
{
    return m_registry ? m_registry->navigationModel() : nullptr;
}

void AppRouter::openModule(const QString &moduleId)
{
    // 同一个模块重复打开直接忽略，否则每次点都重建页面（会丢输入状态）
    if (moduleId.isEmpty() || moduleId == m_currentModuleId)
        return;

    auto *mod = m_registry ? m_registry->findModule(moduleId) : nullptr;
    if (!mod) {
        jjcom::core::Logger::instance().warning(QStringLiteral("router"),
                                                QStringLiteral("未知模块: %1").arg(moduleId));
        return;
    }

    // 先改本地状态，再逐个发信号。QML 里每个绑定各自刷新，顺序无所谓但必须都发。
    m_currentModuleId = moduleId;
    m_currentTitle = mod->displayName();
    m_pageSource = mod->pageSource();        // 这一步才决定 QML 里 Loader 去加载哪个文件
    emit currentModuleIdChanged(moduleId);
    emit currentTitleChanged(m_currentTitle);
    emit pageSourceChanged(m_pageSource);
    jjcom::core::Logger::instance().info(QStringLiteral("router"),
                                          QStringLiteral("切换到模块: %1").arg(moduleId));
}

void AppRouter::setCurrentSessionKey(const QString &sessionKey)
{
    if (m_currentSessionKey == sessionKey)   // 同值不发信号，避免状态栏无谓刷新
        return;
    m_currentSessionKey = sessionKey;
    emit currentSessionKeyChanged(sessionKey);
}

} // namespace jjcom::app
