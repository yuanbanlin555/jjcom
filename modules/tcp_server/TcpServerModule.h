#ifndef JJCOM_MODULES_TCP_SERVER_TCPSERVERMODULE_H
#define JJCOM_MODULES_TCP_SERVER_TCPSERVERMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::tcp_server {

class TcpServerViewModel;

class TcpServerModule : public jjcom::core::IModule {
public:
    TcpServerModule();
    ~TcpServerModule() override;

    QString moduleId() const override { return QStringLiteral("tcp_server"); }
    QString displayName() const override { return QStringLiteral("TCP 服务端"); }
    QString iconText() const override { return QStringLiteral("SRV"); }
    int order() const override { return 30; }
    QUrl pageSource() const override;
    bool initialize(jjcom::core::AppContext &ctx) override;
    void shutdown() override;

private:
    std::unique_ptr<TcpServerViewModel> m_viewModel;
};

} // namespace jjcom::modules::tcp_server

#endif
