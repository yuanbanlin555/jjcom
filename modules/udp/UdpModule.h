#ifndef JJCOM_MODULES_UDP_UDPMODULE_H
#define JJCOM_MODULES_UDP_UDPMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::udp {

class UdpViewModel;

/// UDP 模块。UDP 无连接，所以界面上的"绑定/解绑"对应 ViewModel 的 bound 属性，
/// 不是 connected —— 这也是为什么 UdpPage 里连状态徽标绑的是 bound。
class UdpModule : public jjcom::core::IModule {
public:
    UdpModule();
    ~UdpModule() override;

    QString moduleId() const override { return QStringLiteral("udp"); }
    QString displayName() const override { return QStringLiteral("UDP"); }
    QString iconText() const override { return QStringLiteral("UDP"); }
    int order() const override { return 40; }                 // 40 = 服务端(30)之后、监控(50)之前
    QUrl pageSource() const override;
    bool initialize(jjcom::core::AppContext &ctx) override;   // 建 ViewModel + 注册 "udp" 驱动
    void shutdown() override;                                 // 解绑端口

private:
    std::unique_ptr<UdpViewModel> m_viewModel;
};

} // namespace jjcom::modules::udp

#endif
