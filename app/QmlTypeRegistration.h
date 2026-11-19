#ifndef JJCOM_APP_QMLTYPEREGISTRATION_H
#define JJCOM_APP_QMLTYPEREGISTRATION_H

namespace jjcom::core {
class AppContext;
}

namespace jjcom::app {

/// 集中式 QML 类型注册（唯一一处 qmlRegister* 调用）。
/// 必须在 QQmlApplicationEngine load 之前调用。
void registerQmlTypes(const jjcom::core::AppContext &ctx);

} // namespace jjcom::app

#endif
