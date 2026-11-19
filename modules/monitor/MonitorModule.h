#ifndef JJCOM_MODULES_MONITOR_MONITORMODULE_H
#define JJCOM_MODULES_MONITOR_MONITORMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::monitor {

class MonitorViewModel;

class MonitorModule : public jjcom::core::IModule {
public:
    MonitorModule();
    ~MonitorModule() override;

    QString moduleId() const override { return QStringLiteral("monitor"); }
    QString displayName() const override { return QStringLiteral("数据监控"); }
    QString iconText() const override { return QStringLiteral("MON"); }
    int order() const override { return 50; }
    QUrl pageSource() const override;
    bool initialize(jjcom::core::AppContext &ctx) override;
    void shutdown() override;

private:
    std::unique_ptr<MonitorViewModel> m_viewModel;
};

} // namespace jjcom::modules::monitor

#endif
