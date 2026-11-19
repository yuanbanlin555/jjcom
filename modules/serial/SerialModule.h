#ifndef JJCOM_MODULES_SERIAL_SERIALMODULE_H
#define JJCOM_MODULES_SERIAL_SERIALMODULE_H

#include <memory>

#include "core/module/IModule.h"

namespace jjcom::modules::serial {

class SerialSessionManager;

class SerialModule : public jjcom::core::IModule {
public:
    SerialModule();
    ~SerialModule() override;

    QString moduleId() const override { return QStringLiteral("serial"); }
    QString displayName() const override { return QStringLiteral("串口助手"); }
    QString iconText() const override { return QStringLiteral("COM"); }
    int order() const override { return 10; }
    QUrl pageSource() const override;
    bool initialize(jjcom::core::AppContext &ctx) override;
    void shutdown() override;

private:
    std::unique_ptr<SerialSessionManager> m_sessions;
};

} // namespace jjcom::modules::serial

#endif
