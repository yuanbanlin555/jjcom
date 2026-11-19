#include "modules/ota/OtaModule.h"
#include "modules/ota/OtaViewModel.h"
#include "app/AppContext.h"

#include <QQmlEngine>

namespace jjcom::modules::ota {

OtaModule::OtaModule() = default;
OtaModule::~OtaModule() = default;

QUrl OtaModule::pageSource() const
{
    return QUrl(QStringLiteral("qrc:/qt/qml/jjcom/pages/ota/OtaPage.qml"));
}

bool OtaModule::initialize(jjcom::core::AppContext &ctx)
{
    m_viewModel = std::make_unique<OtaViewModel>(ctx.config);
    qmlRegisterSingletonInstance("jjcom.modules.ota", 1, 0, "OtaView", m_viewModel.get());
    return true;
}

void OtaModule::shutdown()
{
    m_viewModel.reset();
}

} // namespace jjcom::modules::ota
