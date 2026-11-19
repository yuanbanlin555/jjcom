#include "app/AppInitializer.h"
#include "app/AppRouter.h"
#include "app/QmlTypeRegistration.h"

#include "core/config/ConfigService.h"
#include "core/event/EventBus.h"
#include "core/logger/Logger.h"
#include "core/module/ModuleRegistry.h"
#include "core/communication/CommunicationDriverFactory.h"

#include "services/GlobalTrafficService.h"
#include "services/SessionRegistry.h"
#include "services/ThemeService.h"

#include "modules/serial/SerialModule.h"
#include "modules/tcp_client/TcpClientModule.h"
#include "modules/tcp_server/TcpServerModule.h"
#include "modules/udp/UdpModule.h"
#include "modules/monitor/MonitorModule.h"
#include "modules/attitude/AttitudeModule.h"
#include "modules/protocol/ProtocolModule.h"
#include "modules/ota/OtaModule.h"
#include "modules/log/LogModule.h"

namespace jjcom::app {

AppInitializer::AppInitializer() = default;
AppInitializer::~AppInitializer() = default;

bool AppInitializer::initialize()
{
    auto &logger = jjcom::core::Logger::instance();
    logger.info(QStringLiteral("app"), QStringLiteral("应用启动，开始初始化"));

    m_config    = std::make_unique<jjcom::core::ConfigService>();
    m_eventBus  = std::make_unique<jjcom::core::EventBus>();
    m_traffic   = std::make_unique<jjcom::services::GlobalTrafficService>();
    m_sessions  = std::make_unique<jjcom::services::SessionRegistry>();
    m_theme     = std::make_unique<jjcom::services::ThemeService>();
    m_modules   = std::make_unique<jjcom::core::ModuleRegistry>();
    m_drivers   = std::make_unique<jjcom::core::CommunicationDriverFactory>();
    m_router    = std::make_unique<AppRouter>(m_modules.get());

    m_ctx.config   = m_config.get();
    m_ctx.logger   = &logger;
    m_ctx.eventBus = m_eventBus.get();
    m_ctx.traffic  = m_traffic.get();
    m_ctx.sessions = m_sessions.get();
    m_ctx.modules  = m_modules.get();
    m_ctx.drivers  = m_drivers.get();
    m_ctx.theme    = m_theme.get();
    m_ctx.router   = m_router.get();

    // 注册模块
    m_modules->registerModule(std::make_unique<jjcom::modules::serial::SerialModule>());
    m_modules->registerModule(std::make_unique<jjcom::modules::tcp_client::TcpClientModule>());
    m_modules->registerModule(std::make_unique<jjcom::modules::tcp_server::TcpServerModule>());
    m_modules->registerModule(std::make_unique<jjcom::modules::udp::UdpModule>());
    m_modules->registerModule(std::make_unique<jjcom::modules::monitor::MonitorModule>());
    m_modules->registerModule(std::make_unique<jjcom::modules::attitude::AttitudeModule>());
    m_modules->registerModule(std::make_unique<jjcom::modules::protocol::ProtocolModule>());
    m_modules->registerModule(std::make_unique<jjcom::modules::ota::OtaModule>());
    m_modules->registerModule(std::make_unique<jjcom::modules::log::LogModule>());

    if (!m_modules->initializeAll(m_ctx)) {
        logger.error(QStringLiteral("app"), QStringLiteral("模块初始化失败"));
        return false;
    }

    // QML 类型注册必须在引擎 load 之前
    registerQmlTypes(m_ctx);

    logger.info(QStringLiteral("app"), QStringLiteral("初始化完成"));
    return true;
}

void AppInitializer::shutdown()
{
    if (m_modules)
        m_modules->shutdownAll();
}

} // namespace jjcom::app
