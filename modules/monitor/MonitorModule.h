#ifndef JJCOM_MODULES_MONITOR_MONITORMODULE_H
#define JJCOM_MODULES_MONITOR_MONITORMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::monitor {

class MonitorViewModel;

/// 数据监控模块。它自己不建连接，只订阅 GlobalTrafficService 里其它模块的数据，
/// 所以是唯一一个"没有 Driver、只有 ViewModel"的通信类模块。
class MonitorModule : public jjcom::core::IModule {
public:
    MonitorModule();
    ~MonitorModule() override;

    QString moduleId() const override { return QStringLiteral("monitor"); }
    QString displayName() const override { return QStringLiteral("数据监控"); }
    QString iconText() const override { return QStringLiteral("MON"); }
    int order() const override { return 50; }                 // 侧边栏按 order 升序排，50 = 串口/网络之后
    QUrl pageSource() const override;
    bool initialize(jjcom::core::AppContext &ctx) override;   // 建 ViewModel（需要 traffic 服务）
    void shutdown() override;                                 // 退订所有 key，停掉图表定时器

private:
    std::unique_ptr<MonitorViewModel> m_viewModel;
};

} // namespace jjcom::modules::monitor

#endif
