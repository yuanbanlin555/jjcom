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

/// 一个"服务定位器"：把所有全局服务打包成一个结构体，按引用传给各模块。
/// 作用就是让模块不必自己去找单例、也不产生循环依赖 —— 想要什么服务，从 ctx 里取。
/// 注意：这里全是裸指针，只是"借用"，谁创建谁释放（创建者统一是 AppInitializer）。
struct AppContext {
    jjcom::core::ConfigService              *config  = nullptr;   // 配置读写（ini/json）
    jjcom::core::Logger                     *logger  = nullptr;   // 日志
    jjcom::core::EventBus                   *eventBus = nullptr;  // 跨模块事件总线
    jjcom::services::GlobalTrafficService   *traffic = nullptr;   // 全局收发包计数（监控页数据源）
    jjcom::services::SessionRegistry        *sessions = nullptr;  // 会话注册表：key -> ViewModel
    jjcom::core::ModuleRegistry             *modules = nullptr;   // 模块注册表（导航项来源）
    jjcom::core::CommunicationDriverFactory *drivers = nullptr;   // 通信驱动工厂（按类型造驱动）

    // 由 AppInitializer 填充，供 QmlTypeRegistration 使用
    jjcom::services::ThemeService           *theme   = nullptr;   // 主题（深/浅），QML 里的 Theme 绑定它
    jjcom::app::AppRouter                   *router  = nullptr;   // 页面路由（给 QML 的 loader 换页）
};

} // namespace jjcom::core

#endif
