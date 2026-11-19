#ifndef JJCOM_MODULES_PROTOCOL_PROTOCOLMODULE_H
#define JJCOM_MODULES_PROTOCOL_PROTOCOLMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::protocol {

class ProtocolViewModel;

class ProtocolModule : public jjcom::core::IModule {
public:
    ProtocolModule();
    ~ProtocolModule() override;

    QString moduleId() const override { return QStringLiteral("protocol"); }
    QString displayName() const override { return QStringLiteral("协议解析"); }
    QString iconText() const override { return QStringLiteral("PRT"); }
    int order() const override { return 60; }
    QUrl pageSource() const override;
    bool initialize(jjcom::core::AppContext &ctx) override;
    void shutdown() override;

private:
    std::unique_ptr<ProtocolViewModel> m_viewModel;
};

} // namespace jjcom::modules::protocol

#endif
