#ifndef JJCOM_APP_QMLTYPEREGISTRATION_H
#define JJCOM_APP_QMLTYPEREGISTRATION_H

namespace jjcom::core {
class AppContext;
}

namespace jjcom::app {

/// 集中式 QML 类型注册（唯一一处 qmlRegister* 调用）。
/// 必须在 QQmlApplicationEngine load 之前调用。
/// 只接收 const 引用：注册过程不改 ctx，只是把里面的指针取出来交给 QML 引擎。
/// 注意各模块的 ViewModel 不在这里注册，是模块自己 initialize() 时注册的，
/// 所以查某个 QML 单例从哪来，要先看对应 Module 的 initialize。
void registerQmlTypes(const jjcom::core::AppContext &ctx);

} // namespace jjcom::app

#endif
