#include "services/ThemeService.h"
#include "core/config/ConfigService.h"

namespace jjcom::services {

ThemeService::ThemeService(QObject *parent)
    : QObject(parent)
{
    // 启动时从配置读上次的主题；没这个键就默认深色（第二个参数是默认值）
    jjcom::core::ConfigService cfg;
    m_dark = cfg.value(QStringLiteral("core/themeDark"), true).toBool();
}

void ThemeService::setDark(bool dark)
{
    if (m_dark == dark)
        return;                       // 同值直接返回，不发信号（避免无谓的整界面重算）

    m_dark = dark;
    jjcom::core::ConfigService cfg;
    cfg.setValue(QStringLiteral("core/themeDark"), dark);   // 立刻落盘，下次启动沿用
    emit darkChanged(dark);           // 这一句就是"界面变色的开关"
}

} // namespace jjcom::services
