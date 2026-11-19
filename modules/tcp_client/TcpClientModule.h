#ifndef JJCOM_MODULES_TCP_CLIENT_TCPCLIENTMODULE_H
#define JJCOM_MODULES_TCP_CLIENT_TCPCLIENTMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::tcp_client {

class TcpClientViewModel;

class TcpClientModule : public jjcom::core::IModule {
public:
    TcpClientModule();
    ~TcpClientModule() override;

    QString moduleId() const override { return QStringLiteral("tcp_client"); }
    QString displayName() const override { return QStringLiteral("TCP 客户端"); }
    QString iconText() const override { return QStringLiteral("TCP"); }
    int order() const override { return 20; }
    QUrl pageSource() const override;
    bool initialize(jjcom::core::AppContext &ctx) override;
    void shutdown() override;

private:
    std::unique_ptr<TcpClientViewModel> m_viewModel;
};

} // namespace jjcom::modules::tcp_client

#endif
