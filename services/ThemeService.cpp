#include "services/ThemeService.h"
#include "core/config/ConfigService.h"

namespace jjcom::services {

ThemeService::ThemeService(QObject *parent)
    : QObject(parent)
{
    jjcom::core::ConfigService cfg;
    m_dark = cfg.value(QStringLiteral("core/themeDark"), true).toBool();
}

void ThemeService::setDark(bool dark)
{
    if (m_dark == dark)
        return;
    m_dark = dark;
    jjcom::core::ConfigService cfg;
    cfg.setValue(QStringLiteral("core/themeDark"), dark);
    emit darkChanged(dark);
}

} // namespace jjcom::services
