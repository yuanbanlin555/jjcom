#include "app/QmlTypeRegistration.h"
#include "app/AppContext.h"
#include "app/AppRouter.h"

#include "services/ThemeService.h"

#include <QQmlEngine>

namespace jjcom::app {

/// 把 C++ 对象暴露给 QML。
/// qmlRegisterSingletonInstance(模块uri, 主版本, 次版本, QML里用的名字, 实际对象指针)
/// 注册之后，QML 里写 import jjcom.core，就能直接当单例用：ThemeService.dark、AppRouter.openModule(...)。
/// 关键：QML 里"看不见这个变量的定义"是正常的 —— 它整个实现在 C++ 那边，
/// 你在 QmlTypeRegistration.h/cpp 里能查到名字注册在哪，但属性的真身要去 ThemeService.h 找。
void registerQmlTypes(const jjcom::core::AppContext &ctx)
{
    // 核心单例：AppRouter（页面路由）、ThemeService（主题）
    // 各模块自己的 ViewModel 不在这里注册，而是由模块在 initialize() 里各自
    // qmlRegisterSingletonInstance("jjcom.modules.serial", ...) 注册
    if (ctx.router)
        qmlRegisterSingletonInstance("jjcom.core", 1, 0, "AppRouter", ctx.router);
    if (ctx.theme)
        qmlRegisterSingletonInstance("jjcom.core", 1, 0, "ThemeService", ctx.theme);
}

} // namespace jjcom::app
