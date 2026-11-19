#include "modules/udp/UdpModule.h"

#include "modules/udp/UdpDriver.h"
#include "modules/udp/UdpViewModel.h"
#include "app/AppContext.h"
#include "core/communication/CommunicationDriverFactory.h"

#include <QQmlEngine>

namespace jjcom::modules::udp {

UdpModule::UdpModule() = default;
UdpModule::~UdpModule() = default;

QUrl UdpModule::pageSource() const
{
    return QUrl(QStringLiteral("qrc:/qt/qml/jjcom/pages/udp/UdpPage.qml"));
}

bool UdpModule::initialize(jjcom::core::AppContext &ctx)
{
    if (ctx.drivers) {
        ctx.drivers->registerDriver(QStringLiteral("udp"), [](QObject *parent) {
            return new UdpDriver(parent);
        });
    }

    m_viewModel = std::make_unique<UdpViewModel>(ctx.traffic, ctx.config);
    qmlRegisterSingletonInstance("jjcom.modules.udp", 1, 0, "UdpViewModel",
                                 m_viewModel.get());
    return true;
}

void UdpModule::shutdown()
{
    m_viewModel.reset();
}

} // namespace jjcom::modules::udp
