#ifndef JJCOM_MODULES_SERIAL_SERIALMODULE_H
#define JJCOM_MODULES_SERIAL_SERIALMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::serial {

class SerialSessionManager;

/// 串口模块。这里只做"登记"工作：告诉框架叫什么、页面在哪、初始化时把 ViewModel 建起来。
/// 它自己不含任何业务逻辑，真正的收发在 SerialSessionManager / SerialViewModel / SerialDriver 里。
/// 想加一个新功能页，就照这个类抄一份。
class SerialModule : public jjcom::core::IModule {
public:
    SerialModule();
    ~SerialModule() override;

    QString moduleId() const override { return QStringLiteral("serial"); }       // 供 AppRouter 定位
    QString displayName() const override { return QStringLiteral("串口助手"); } // 侧边导航文字
    QString iconText() const override { return QStringLiteral("COM"); }         // 导航图标（字体字符）
    int order() const override { return 10; }                                    // 导航排序：10 排最上
    QUrl pageSource() const override;                                            // 页面 qrc 路径，写在 .cpp
    bool initialize(jjcom::core::AppContext &ctx) override;                      // 建 ViewModel、注册驱动
    void shutdown() override;                                                    // 关端口、注销会话

private:
    // 串口比别的模块多一层：一个模块管多个会话，所以持有的是 SessionManager 而不是单个 ViewModel
    std::unique_ptr<SerialSessionManager> m_sessions;
};

} // namespace jjcom::modules::serial

#endif
