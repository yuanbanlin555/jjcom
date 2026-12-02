#ifndef JJCOM_MODULES_OTA_OTAMODULE_H
#define JJCOM_MODULES_OTA_OTAMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::ota {

class OtaViewModel;

/// 固件升级模块（STM32 Bootloader / ESP32 透传两条通道）。
/// 注意 OTA 用的是"独立连接"：它不借用串口页已经打开的端口，
/// 所以同一端口被串口页占着时必须先关掉，否则打开失败 —— 界面那条提示就是这个意思。
class OtaModule : public jjcom::core::IModule {
public:
    OtaModule();
    ~OtaModule() override;

    QString moduleId() const override { return QStringLiteral("ota"); }
    QString displayName() const override { return QStringLiteral("固件升级"); }
    QString iconText() const override { return QStringLiteral("OTA"); }
    int order() const override { return 65; }                 // 65 = 姿态(55)之后、日志(70)之前
    QUrl pageSource() const override;
    bool initialize(jjcom::core::AppContext &ctx) override;   // 建 ViewModel + 注册 "ota" 驱动
    void shutdown() override;                                 // 中止进行中的烧录

private:
    std::unique_ptr<OtaViewModel> m_viewModel;
};

} // namespace jjcom::modules::ota

#endif
