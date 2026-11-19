#include "modules/tcp_server/TcpServerModule.h"

#include "modules/tcp_server/TcpServerDriver.h"
#include "modules/tcp_server/TcpServerViewModel.h"
#include "app/AppContext.h"
#include "core/communication/CommunicationDriverFactory.h"

#include <QQmlEngine>

namespace jjcom::modules::tcp_server {

TcpServerModule::TcpServerModule() = default;
TcpServerModule::~TcpServerModule() = default;

QUrl TcpServerModule::pageSource() const
{
    return QUrl(QStringLiteral("qrc:/qt/qml/jjcom/pages/tcp_server/TcpServerPage.qml"));
}

bool TcpServerModule::initialize(jjcom::core::AppContext &ctx)
{
    if (ctx.drivers) {
        ctx.drivers->registerDriver(QStringLiteral("tcp_server"), [](QObject *parent) {
            return new TcpServerDriver(parent);
        });
    }

    m_viewModel = std::make_unique<TcpServerViewModel>(ctx.traffic, ctx.config);
    qmlRegisterSingletonInstance("jjcom.modules.tcp_server", 1, 0, "TcpServerViewModel",
                                 m_viewModel.get());
    return true;
}

void TcpServerModule::shutdown()
{
    m_viewModel.reset();
}

} // namespace jjcom::modules::tcp_server
