#include "modules/serial/SerialModule.h"
#include "modules/serial/SerialSessionManager.h"
#include "modules/serial/SerialDriver.h"
#include "app/AppContext.h"
#include "core/communication/CommunicationDriverFactory.h"

#include <QQmlEngine>

namespace jjcom::modules::serial {

SerialModule::SerialModule() = default;
SerialModule::~SerialModule() = default;

QUrl SerialModule::pageSource() const
{
    return QUrl(QStringLiteral("qrc:/qt/qml/jjcom/pages/serial/SerialPage.qml"));
}

bool SerialModule::initialize(jjcom::core::AppContext &ctx)
{
    // 注册到驱动工厂：姿态模块（N200Pro 惯导）等通过 ctx.drivers->create("serial")
    // 复用同一套 Win32 串口实现，避免模块之间直接 include 对方的驱动类
    if (ctx.drivers)
        ctx.drivers->registerDriver(QStringLiteral("serial"),
                                    [](QObject *parent) { return new SerialDriver(parent); });

    m_sessions = std::make_unique<SerialSessionManager>(ctx.traffic, ctx.config, ctx.sessions,
                                                         ctx.router);
    qmlRegisterSingletonInstance("jjcom.modules.serial", 1, 0, "SerialSessions",
                                 m_sessions.get());
    return true;
}

void SerialModule::shutdown()
{
    m_sessions.reset();
}

} // namespace jjcom::modules::serial
