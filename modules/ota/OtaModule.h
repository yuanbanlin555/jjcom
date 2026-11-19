#ifndef JJCOM_MODULES_OTA_OTAMODULE_H
#define JJCOM_MODULES_OTA_OTAMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::ota {

class OtaViewModel;

class OtaModule : public jjcom::core::IModule {
public:
    OtaModule();
    ~OtaModule() override;

    QString moduleId() const override { return QStringLiteral("ota"); }
    QString displayName() const override { return QStringLiteral("固件升级"); }
    QString iconText() const override { return QStringLiteral("OTA"); }
    int order() const override { return 65; }
    QUrl pageSource() const override;
    bool initialize(jjcom::core::AppContext &ctx) override;
    void shutdown() override;

private:
    std::unique_ptr<OtaViewModel> m_viewModel;
};

} // namespace jjcom::modules::ota

#endif
