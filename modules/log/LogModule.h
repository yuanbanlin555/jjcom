#ifndef JJCOM_MODULES_LOG_LOGMODULE_H
#define JJCOM_MODULES_LOG_LOGMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::log {

class LogViewModel;

/// 日志中心模块。展示 Logger 里的运行日志，支持级别过滤、关键字搜索、导出 CSV/TXT。
/// 它不注册任何驱动 —— 数据来源是 Logger 单例，不需要连接。
class LogModule : public jjcom::core::IModule {
public:
    LogModule();
    ~LogModule() override;

    QString moduleId() const override { return QStringLiteral("log"); }
    QString displayName() const override { return QStringLiteral("日志中心"); }
    QString iconText() const override { return QStringLiteral("LOG"); }
    int order() const override { return 70; }                 // 排在最后
    QUrl pageSource() const override;
    bool initialize(jjcom::core::AppContext &ctx) override;   // 建 ViewModel（内含 LogModel + 过滤代理）
    void shutdown() override;                                 // 断开 Logger 与模型的连接，避免退出时野指针

private:
    std::unique_ptr<LogViewModel> m_viewModel;
};

} // namespace jjcom::modules::log

#endif
