#include "modules/protocol/ProtocolModule.h"
#include "modules/protocol/ProtocolViewModel.h"
#include "app/AppContext.h"

#include <QQmlEngine>

namespace jjcom::modules::protocol {

ProtocolModule::ProtocolModule() = default;
ProtocolModule::~ProtocolModule() = default;

QUrl ProtocolModule::pageSource() const
{
    return QUrl(QStringLiteral("qrc:/qt/qml/jjcom/pages/protocol/ProtocolPage.qml"));
}

bool ProtocolModule::initialize(jjcom::core::AppContext &ctx)
{
    Q_UNUSED(ctx);
    m_viewModel = std::make_unique<ProtocolViewModel>();
    qmlRegisterSingletonInstance("jjcom.modules.protocol", 1, 0, "ProtocolViewModel",
                                 m_viewModel.get());
    return true;
}

void ProtocolModule::shutdown()
{
    m_viewModel.reset();
}

} // namespace jjcom::modules::protocol
