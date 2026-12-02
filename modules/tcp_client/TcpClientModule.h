#ifndef JJCOM_MODULES_TCP_CLIENT_TCPCLIENTMODULE_H
#define JJCOM_MODULES_TCP_CLIENT_TCPCLIENTMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::tcp_client {

class TcpClientViewModel;

/// TCP 客户端模块。单会话模式：一个模块只有一个 ViewModel，所以没有 SessionManager 那一层。
/// （串口模块支持多标签，才需要多一层管理；TCP 客户端自带一个"当前连接"的语义）
class TcpClientModule : public jjcom::core::IModule {
public:
    TcpClientModule();
    ~TcpClientModule() override;

    QString moduleId() const override { return QStringLiteral("tcp_client"); }   // 供 AppRouter 定位
    QString displayName() const override { return QStringLiteral("TCP 客户端"); }
    QString iconText() const override { return QStringLiteral("TCP"); }
    int order() const override { return 20; }                                    // 排在串口后面
    QUrl pageSource() const override;
    bool initialize(jjcom::core::AppContext &ctx) override;   // 建 ViewModel + 注册 "tcp_client" 驱动
    void shutdown() override;                                 // 断开连接、注销驱动

private:
    // 单例 ViewModel：注册成 QML 单例 TcpClientViewModel，页面里直接按名字用，不需要 vm 指针中转
    std::unique_ptr<TcpClientViewModel> m_viewModel;
};

} // namespace jjcom::modules::tcp_client

#endif
