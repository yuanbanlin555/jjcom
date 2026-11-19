#include "modules/attitude/AttitudeModule.h"
#include "modules/attitude/AttitudeViewModel.h"
#include "app/AppContext.h"

#include <QQmlEngine>

namespace jjcom::modules::attitude {

AttitudeModule::AttitudeModule() = default;
AttitudeModule::~AttitudeModule() = default;

QUrl AttitudeModule::pageSource() const
{
    return QUrl(QStringLiteral("qrc:/qt/qml/jjcom/pages/attitude/AttitudePage.qml"));
}

bool AttitudeModule::initialize(jjcom::core::AppContext &ctx)
{
    m_viewModel = std::make_unique<AttitudeViewModel>(ctx.drivers, ctx.traffic, ctx.config);
    qmlRegisterSingletonInstance("jjcom.modules.attitude", 1, 0, "AttitudeViewModel",
                                 m_viewModel.get());
    return true;
}

void AttitudeModule::shutdown()
{
    m_viewModel.reset();
}

} // namespace jjcom::modules::attitude
