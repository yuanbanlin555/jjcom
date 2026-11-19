#ifndef JJCOM_APP_APPCONTEXT_H
#define JJCOM_APP_APPCONTEXT_H

namespace jjcom::core {
class ConfigService;
class Logger;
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
}

namespace jjcom::core {

struct AppContext {
    jjcom::core::ConfigService              *config  = nullptr;
    jjcom::core::Logger                     *logger  = nullptr;
    jjcom::core::EventBus                   *eventBus = nullptr;
    jjcom::services::GlobalTrafficService   *traffic = nullptr;
    jjcom::services::SessionRegistry        *sessions = nullptr;
    jjcom::core::ModuleRegistry             *modules = nullptr;
    jjcom::core::CommunicationDriverFactory *drivers = nullptr;

    // 由 AppInitializer 填充，供 QmlTypeRegistration 使用
    jjcom::services::ThemeService           *theme   = nullptr;
    jjcom::app::AppRouter                   *router  = nullptr;
};

} // namespace jjcom::core

#endif
