#include "core/config/ConfigService.h"

#include <QCoreApplication>
#include <QSettings>

namespace jjcom::core {

ConfigService::ConfigService(QObject *parent)
    : QObject(parent)
{
    QCoreApplication::setOrganizationName(QStringLiteral("jjcom"));
    QCoreApplication::setApplicationName(QStringLiteral("SerialAssistant"));
}

QVariant ConfigService::value(const QString &key, const QVariant &defaultValue) const
{
    QSettings s;
    return s.value(key, defaultValue);
}

void ConfigService::setValue(const QString &key, const QVariant &value)
{
    QSettings s;
    s.setValue(key, value);
}

QVariant ConfigService::moduleValue(const QString &moduleId, const QString &key,
                                    const QVariant &defaultValue) const
{
    return value(QStringLiteral("modules/%1/%2").arg(moduleId, key), defaultValue);
}

void ConfigService::setModuleValue(const QString &moduleId, const QString &key, const QVariant &value)
{
    setValue(QStringLiteral("modules/%1/%2").arg(moduleId, key), value);
}

} // namespace jjcom::core
