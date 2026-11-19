#ifndef JJCOM_MODULES_LOG_LOGMODULE_H
#define JJCOM_MODULES_LOG_LOGMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::log {

class LogViewModel;

class LogModule : public jjcom::core::IModule {
public:
    LogModule();
    ~LogModule() override;

    QString moduleId() const override { return QStringLiteral("log"); }
    QString displayName() const override { return QStringLiteral("日志中心"); }
    QString iconText() const override { return QStringLiteral("LOG"); }
    int order() const override { return 70; }
    QUrl pageSource() const override;
    bool initialize(jjcom::core::AppContext &ctx) override;
    void shutdown() override;

private:
    std::unique_ptr<LogViewModel> m_viewModel;
};

} // namespace jjcom::modules::log

#endif
