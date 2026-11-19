#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QIcon>

#include "app/AppInitializer.h"
#include "app/AppRouter.h"

#include "core/logger/Logger.h"

#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    // 设置任务栏和窗口图标（资源由 qt_add_qml_module 嵌入，路径为 :/qt/qml/jjcom/...）
    app.setWindowIcon(QIcon(QStringLiteral(":/qt/qml/jjcom/assets/1.png")));

    jjcom::app::AppInitializer initializer;
    if (!initializer.initialize()) {
        jjcom::core::Logger::instance().error(QStringLiteral("app"),
                                               QStringLiteral("初始化失败，退出"));
        return -1;
    }

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, []() { QCoreApplication::exit(-1); },
                     Qt::QueuedConnection);

    engine.loadFromModule("jjcom", "Main");

    // 默认打开串口模块
    if (auto *router = initializer.router())
        router->openModule(QStringLiteral("serial"));

    const int ret = app.exec();
    initializer.shutdown();
    return ret;
}
