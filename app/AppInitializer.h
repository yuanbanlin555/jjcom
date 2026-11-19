#ifndef JJCOM_APP_APPINITIALIZER_H
#define JJCOM_APP_APPINITIALIZER_H

#include <QObject>
#include <memory>

#include "app/AppContext.h"

namespace jjcom::core {
class ConfigService;
class EventBus;
class ModuleRegistry;
class CommunicationDriverFactory;
}

namespace jjcom::services {
class GlobalTrafficService;
class SessionRegistry;
class ThemeService;
}

namespace jjcom::app {

class AppRouter;

/// 应用初始化器：创建所有服务，注册模块与 QML 类型。
class AppInitializer {
public:
    AppInitializer();
    ~AppInitializer();

    bool initialize();
    void shutdown();

    jjcom::core::AppContext context() const { return m_ctx; }
    AppRouter *router() const { return m_router.get(); }
    jjcom::services::ThemeService *theme() const { return m_theme.get(); }

private:
    std::unique_ptr<jjcom::core::ConfigService>           m_config;
    std::unique_ptr<jjcom::core::EventBus>                m_eventBus;
    std::unique_ptr<jjcom::services::GlobalTrafficService> m_traffic;
    std::unique_ptr<jjcom::services::SessionRegistry>     m_sessions;
    std::unique_ptr<jjcom::services::ThemeService>        m_theme;
    std::unique_ptr<jjcom::core::ModuleRegistry>          m_modules;
    std::unique_ptr<jjcom::core::CommunicationDriverFactory> m_drivers;
    std::unique_ptr<AppRouter>                            m_router;

    jjcom::core::AppContext m_ctx;
};

} // namespace jjcom::app

#endif
