#ifndef JJCOM_CORE_MODULEREGISTRY_H
#define JJCOM_CORE_MODULEREGISTRY_H

#include <QObject>
#include <vector>
#include <memory>

#include "core/module/IModule.h"
#include "core/module/ModuleListModel.h"

namespace jjcom::core {

class AppContext;

/// 模块注册表：持有所有 IModule，负责统一初始化/关停，并把模块清单喂给导航模型。
/// 它是唯一"知道全部模块"的地方，模块之间不互相认识。
class ModuleRegistry : public QObject {
    Q_OBJECT
public:
    explicit ModuleRegistry(QObject *parent = nullptr);

    void registerModule(std::unique_ptr<IModule> module);   // 接管所有权（move 进去）
    bool initializeAll(AppContext &ctx);                    // 先建导航模型，再逐个 initialize
    void shutdownAll();                                     // 逆序关停

    ModuleListModel *navigationModel() { return &m_model; } // 侧边导航直接绑这个 QAbstractListModel
    IModule *findModule(const QString &moduleId) const;     // 按 id 找模块，找不到返回 nullptr

private:
    std::vector<std::unique_ptr<IModule>> m_modules;   // 顺序即注册顺序
    ModuleListModel m_model;                           // 按值持有，随本对象一起存活
};

} // namespace jjcom::core

#endif
