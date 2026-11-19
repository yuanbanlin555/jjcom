#include "modules/monitor/MonitorModule.h"
#include "modules/monitor/MonitorViewModel.h"
#include "app/AppContext.h"

#include <QQmlEngine>

namespace jjcom::modules::monitor {

MonitorModule::MonitorModule() = default;
MonitorModule::~MonitorModule() = default;

QUrl MonitorModule::pageSource() const
{
    return QUrl(QStringLiteral("qrc:/qt/qml/jjcom/pages/monitor/MonitorPage.qml"));
}

bool MonitorModule::initialize(jjcom::core::AppContext &ctx)
{
    m_viewModel = std::make_unique<MonitorViewModel>(ctx.traffic);
    qmlRegisterSingletonInstance("jjcom.modules.monitor", 1, 0, "MonitorViewModel",
                                 m_viewModel.get());
    return true;
}

void MonitorModule::shutdown()
{
    m_viewModel.reset();
}

} // namespace jjcom::modules::monitor
