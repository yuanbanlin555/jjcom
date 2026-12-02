#ifndef JJCOM_MODULES_ATTITUDE_ATTITUDEMODULE_H
#define JJCOM_MODULES_ATTITUDE_ATTITUDEMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::attitude {

class AttitudeViewModel;

/// 姿态仪表模块：向 QML 注册 AttitudeViewModel（N200Pro 惯导接入）
/// 和串口模块是两套独立实现：姿态页自己也开串口（driverKey 是 attitude#0），
/// 不走串口模块的多标签管理，这样惯导链路上的 HI91 解析不用塞进通用串口流程里。
class AttitudeModule : public jjcom::core::IModule {
public:
    AttitudeModule();
    ~AttitudeModule() override;

    QString moduleId() const override { return QStringLiteral("attitude"); }
    QString displayName() const override { return QStringLiteral("姿态仪表"); }
    QString iconText() const override { return QStringLiteral("ATT"); }
    int order() const override { return 55; }                // 排在监控页之后
    QUrl pageSource() const override;
    bool initialize(jjcom::core::AppContext &ctx) override;   // 建 ViewModel + 注册 "attitude" 驱动
    void shutdown() override;                                 // 关串口、停 N200 工作线程

private:
    std::unique_ptr<AttitudeViewModel> m_viewModel;
};

} // namespace jjcom::modules::attitude

#endif // JJCOM_MODULES_ATTITUDE_ATTITUDEMODULE_H
