#include "core/module/ModuleRegistry.h"
#include "core/logger/Logger.h"

namespace jjcom::core {

ModuleRegistry::ModuleRegistry(QObject *parent)
    : QObject(parent)
{
}

void ModuleRegistry::registerModule(std::unique_ptr<IModule> module)
{
    if (!module)
        return;
    Logger::instance().info(QStringLiteral("app"),
                            QStringLiteral("注册模块: %1").arg(module->moduleId()));
    m_modules.push_back(std::move(module));
}

bool ModuleRegistry::initializeAll(AppContext &ctx)
{
    QList<ModuleDescriptor> descriptors;
    for (const auto &m : m_modules) {
        descriptors.append({m->moduleId(), m->displayName(), m->iconText(), m->order()});
    }
    m_model.setModules(descriptors);

    for (const auto &m : m_modules) {
        if (!m->initialize(ctx)) {
            Logger::instance().error(QStringLiteral("app"),
                                     QStringLiteral("模块初始化失败: %1").arg(m->moduleId()));
            return false;
        }
    }
    return true;
}

void ModuleRegistry::shutdownAll()
{
    for (auto it = m_modules.rbegin(); it != m_modules.rend(); ++it) {
        (*it)->shutdown();
    }
}

IModule *ModuleRegistry::findModule(const QString &moduleId) const
{
    for (const auto &m : m_modules) {
        if (m->moduleId() == moduleId)
            return m.get();
    }
    return nullptr;
}

} // namespace jjcom::core
