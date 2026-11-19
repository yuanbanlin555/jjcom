#include "app/QmlTypeRegistration.h"
#include "app/AppContext.h"
#include "app/AppRouter.h"

#include "services/ThemeService.h"

#include <QQmlEngine>

namespace jjcom::app {

void registerQmlTypes(const jjcom::core::AppContext &ctx)
{
    // 核心单例：AppRouter（页面路由）、ThemeService（主题）
    // 由各模块在 initialize() 内通过 qmlRegisterSingletonInstance 注册自己的 ViewModel
    if (ctx.router)
        qmlRegisterSingletonInstance("jjcom.core", 1, 0, "AppRouter", ctx.router);
    if (ctx.theme)
        qmlRegisterSingletonInstance("jjcom.core", 1, 0, "ThemeService", ctx.theme);
}

} // namespace jjcom::app
