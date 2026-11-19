#include "modules/tcp_client/TcpClientModule.h"

#include "modules/tcp_client/TcpClientDriver.h"
#include "modules/tcp_client/TcpClientViewModel.h"
#include "app/AppContext.h"
#include "core/communication/CommunicationDriverFactory.h"

#include <QQmlEngine>

namespace jjcom::modules::tcp_client {

TcpClientModule::TcpClientModule() = default;
TcpClientModule::~TcpClientModule() = default;

QUrl TcpClientModule::pageSource() const
{
    return QUrl(QStringLiteral("qrc:/qt/qml/jjcom/pages/tcp_client/TcpClientPage.qml"));
}

bool TcpClientModule::initialize(jjcom::core::AppContext &ctx)
{
    if (ctx.drivers) {
        ctx.drivers->registerDriver(QStringLiteral("tcp_client"), [](QObject *parent) {
            return new TcpClientDriver(parent);
        });
    }

    m_viewModel = std::make_unique<TcpClientViewModel>(ctx.traffic, ctx.config);
    qmlRegisterSingletonInstance("jjcom.modules.tcp_client", 1, 0, "TcpClientViewModel",
                                 m_viewModel.get());
    return true;
}

void TcpClientModule::shutdown()
{
    m_viewModel.reset();
}

} // namespace jjcom::modules::tcp_client
