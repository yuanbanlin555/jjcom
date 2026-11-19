#ifndef JJCOM_CORE_MODULEREGISTRY_H
#define JJCOM_CORE_MODULEREGISTRY_H

#include <QObject>
#include <vector>
#include <memory>

#include "core/module/IModule.h"
#include "core/module/ModuleListModel.h"

namespace jjcom::core {

class AppContext;

class ModuleRegistry : public QObject {
    Q_OBJECT
public:
    explicit ModuleRegistry(QObject *parent = nullptr);

    void registerModule(std::unique_ptr<IModule> module);
    bool initializeAll(AppContext &ctx);
    void shutdownAll();

    ModuleListModel *navigationModel() { return &m_model; }
    IModule *findModule(const QString &moduleId) const;

private:
    std::vector<std::unique_ptr<IModule>> m_modules;
    ModuleListModel m_model;
};

} // namespace jjcom::core

#endif
