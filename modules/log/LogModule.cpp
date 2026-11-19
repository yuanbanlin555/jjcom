#include "modules/log/LogModule.h"
#include "modules/log/LogViewModel.h"
#include "app/AppContext.h"

#include <QQmlEngine>

namespace jjcom::modules::log {

LogModule::LogModule() = default;
LogModule::~LogModule() = default;

QUrl LogModule::pageSource() const
{
    return QUrl(QStringLiteral("qrc:/qt/qml/jjcom/pages/log/LogPage.qml"));
}

bool LogModule::initialize(jjcom::core::AppContext &ctx)
{
    Q_UNUSED(ctx);
    m_viewModel = std::make_unique<LogViewModel>();
    qmlRegisterSingletonInstance("jjcom.modules.log", 1, 0, "LogViewModel", m_viewModel.get());
    return true;
}

void LogModule::shutdown()
{
}

} // namespace jjcom::modules::log
