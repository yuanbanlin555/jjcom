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
    m_modules.push_back(std::move(module));   // move：所有权转给注册表，调用方不再持有
}

bool ModuleRegistry::initializeAll(AppContext &ctx)
{
    // 先把清单转成导航模型 —— 必须在 initialize 之前，
    // 这样模块在自己的 initialize 里就能改导航项（有些模块会动态隐藏/改名）。
    QList<ModuleDescriptor> descriptors;
    for (const auto &m : m_modules) {
        descriptors.append({m->moduleId(), m->displayName(), m->iconText(), m->order()});
    }
    m_model.setModules(descriptors);

    // 再逐个初始化。任一失败即整体失败（不做部分启动，避免界面出现半残状态）。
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
    // 逆序：后初始化的先关，符合"先建的先活到最后"的依赖习惯
    for (auto it = m_modules.rbegin(); it != m_modules.rend(); ++it) {
        (*it)->shutdown();
    }
}

IModule *ModuleRegistry::findModule(const QString &moduleId) const
{
    // 线性查找：模块数量个位数，无需 map
    for (const auto &m : m_modules) {
        if (m->moduleId() == moduleId)
            return m.get();
    }
    return nullptr;
}

} // namespace jjcom::core
