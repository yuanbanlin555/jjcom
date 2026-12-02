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

/// 启动顺序是有讲究的：先造基础服务，再让模块去拿，最后才注册 QML 类型。
bool AppInitializer::initialize()
{
    auto &logger = jjcom::core::Logger::instance();
    logger.info(QStringLiteral("app"), QStringLiteral("应用启动，开始初始化"));

    // 第一阶段：创建基础服务。这些谁都不依赖谁，new 出来即可。
    // 用 unique_ptr 持有，析构自动回收；下面 AppContext 里存的是 .get() 借出去的裸指针。
    m_config    = std::make_unique<jjcom::core::ConfigService>();
    m_eventBus  = std::make_unique<jjcom::core::EventBus>();
    m_traffic   = std::make_unique<jjcom::services::GlobalTrafficService>();
    m_sessions  = std::make_unique<jjcom::services::SessionRegistry>();
    m_theme     = std::make_unique<jjcom::services::ThemeService>();
    m_modules   = std::make_unique<jjcom::core::ModuleRegistry>();
    m_drivers   = std::make_unique<jjcom::core::CommunicationDriverFactory>();
    m_router    = std::make_unique<AppRouter>(m_modules.get());   // 路由需要模块表来解析页面

    // 第二阶段：打包成 AppContext。之后所有模块只认 ctx，不再直接碰成员变量。
    m_ctx.config   = m_config.get();
    m_ctx.logger   = &logger;
    m_ctx.eventBus = m_eventBus.get();
    m_ctx.traffic  = m_traffic.get();
    m_ctx.sessions = m_sessions.get();
    m_ctx.modules  = m_modules.get();
    m_ctx.drivers  = m_drivers.get();
    m_ctx.theme    = m_theme.get();
    m_ctx.router   = m_router.get();

    // 第三阶段：注册模块。这里只登记"有哪些模块"，还没初始化。
    // 顺序决定侧边导航的默认顺序（模块自己的 order() 也会参与排序）。
    m_modules->registerModule(std::make_unique<jjcom::modules::serial::SerialModule>());
    m_modules->registerModule(std::make_unique<jjcom::modules::tcp_client::TcpClientModule>());
    m_modules->registerModule(std::make_unique<jjcom::modules::tcp_server::TcpServerModule>());
    m_modules->registerModule(std::make_unique<jjcom::modules::udp::UdpModule>());
    m_modules->registerModule(std::make_unique<jjcom::modules::monitor::MonitorModule>());
    m_modules->registerModule(std::make_unique<jjcom::modules::attitude::AttitudeModule>());
    m_modules->registerModule(std::make_unique<jjcom::modules::protocol::ProtocolModule>());
    m_modules->registerModule(std::make_unique<jjcom::modules::ota::OtaModule>());
    m_modules->registerModule(std::make_unique<jjcom::modules::log::LogModule>());

    // 第四阶段：让每个模块自己 initialize(ctx)，在里面创建 ViewModel、注册驱动与会话。
    // 任一模块失败就整体启动失败 —— 因为导航项已经建好了，缺模块会留下死链接。
    if (!m_modules->initializeAll(m_ctx)) {
        logger.error(QStringLiteral("app"), QStringLiteral("模块初始化失败"));
        return false;
    }

    // 第五阶段：QML 类型注册必须在引擎 load 之前，否则 QML 里 import jjcom.xxx 找不到类型。
    registerQmlTypes(m_ctx);

    logger.info(QStringLiteral("app"), QStringLiteral("初始化完成"));
    return true;
}

void AppInitializer::shutdown()
{
    if (m_modules)
        m_modules->shutdownAll();   // 先关业务（串口/套接字），再让成员析构，顺序不能反
}

} // namespace jjcom::app
