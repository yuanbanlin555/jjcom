#ifndef JJCOM_MODULES_TCP_SERVER_TCPSERVERMODULE_H
#define JJCOM_MODULES_TCP_SERVER_TCPSERVERMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::tcp_server {

class TcpServerViewModel;

/// TCP 服务端模块。单 ViewModel，但内部会有多个通道（每个接入的客户端一个 channelId），
/// 所以"发送目标"下拉框在页面上是必选项（全部客户端 / 指定某一个）。
class TcpServerModule : public jjcom::core::IModule {
public:
    TcpServerModule();
    ~TcpServerModule() override;

    QString moduleId() const override { return QStringLiteral("tcp_server"); }
    QString displayName() const override { return QStringLiteral("TCP 服务端"); }
    QString iconText() const override { return QStringLiteral("SRV"); }
    int order() const override { return 30; }                 // 30 = 客户端(20)之后、UDP(40)之前
    QUrl pageSource() const override;
    bool initialize(jjcom::core::AppContext &ctx) override;   // 建 ViewModel + 注册 "tcp_server" 驱动
    void shutdown() override;                                 // 停止监听并断开所有客户端

private:
    std::unique_ptr<TcpServerViewModel> m_viewModel;
};

} // namespace jjcom::modules::tcp_server

#endif
