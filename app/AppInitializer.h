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
/// 全项目只有这里 new 全局单件，其他地方都通过 AppContext 借裸指针，
/// 所以它既是"组装点"，也是唯一的所有权持有者。
class AppInitializer {
public:
    AppInitializer();
    ~AppInitializer();

    bool initialize();   // 建服务 -> 填 context -> 注册模块 -> 初始化模块 -> 注册 QML 类型
    void shutdown();     // 逆序关停模块，释放串口/套接字等资源

    jjcom::core::AppContext context() const { return m_ctx; }   // 结构体很小，按值返回无开销
    AppRouter *router() const { return m_router.get(); }
    jjcom::services::ThemeService *theme() const { return m_theme.get(); }

private:
    // unique_ptr = "拥有"。AppContext 里的裸指针只是借用，不参与释放。
    // 成员按声明逆序析构：m_router 最先释放，m_config 最后释放。
    std::unique_ptr<jjcom::core::ConfigService>           m_config;
    std::unique_ptr<jjcom::core::EventBus>                m_eventBus;
    std::unique_ptr<jjcom::services::GlobalTrafficService> m_traffic;
    std::unique_ptr<jjcom::services::SessionRegistry>     m_sessions;
    std::unique_ptr<jjcom::services::ThemeService>        m_theme;
    std::unique_ptr<jjcom::core::ModuleRegistry>          m_modules;
    std::unique_ptr<jjcom::core::CommunicationDriverFactory> m_drivers;
    std::unique_ptr<AppRouter>                            m_router;

    jjcom::core::AppContext m_ctx;   // 只是把上面这些指针打包，本身不拥有任何对象
};

} // namespace jjcom::app

#endif
