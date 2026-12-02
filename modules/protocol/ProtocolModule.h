#ifndef JJCOM_MODULES_PROTOCOL_PROTOCOLMODULE_H
#define JJCOM_MODULES_PROTOCOL_PROTOCOLMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::protocol {

class ProtocolViewModel;

/// 协议解析模块。纯离线工具页：不连任何端口，用户手动粘数据进来切帧，
/// 所以它一个驱动都不注册，只依赖 ProtocolRegistry（三个内置解析器启动时注册）。
class ProtocolModule : public jjcom::core::IModule {
public:
    ProtocolModule();
    ~ProtocolModule() override;

    QString moduleId() const override { return QStringLiteral("protocol"); }
    QString displayName() const override { return QStringLiteral("协议解析"); }
    QString iconText() const override { return QStringLiteral("PRT"); }
    int order() const override { return 60; }                 // 60 = 在监控/姿态之后、日志之前
    QUrl pageSource() const override;
    bool initialize(jjcom::core::AppContext &ctx) override;   // 建 ViewModel + 注册内置解析器
    void shutdown() override;                                 // 注销解析器（否则再次初始化会重复注册）

private:
    std::unique_ptr<ProtocolViewModel> m_viewModel;
};

} // namespace jjcom::modules::protocol

#endif
