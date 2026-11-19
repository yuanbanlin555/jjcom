#ifndef JJCOM_MODULES_UDP_UDPMODULE_H
#define JJCOM_MODULES_UDP_UDPMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::udp {

class UdpViewModel;

class UdpModule : public jjcom::core::IModule {
public:
    UdpModule();
    ~UdpModule() override;

    QString moduleId() const override { return QStringLiteral("udp"); }
    QString displayName() const override { return QStringLiteral("UDP"); }
    QString iconText() const override { return QStringLiteral("UDP"); }
    int order() const override { return 40; }
    QUrl pageSource() const override;
    bool initialize(jjcom::core::AppContext &ctx) override;
    void shutdown() override;

private:
    std::unique_ptr<UdpViewModel> m_viewModel;
};

} // namespace jjcom::modules::udp

#endif
