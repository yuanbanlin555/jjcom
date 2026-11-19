#ifndef JJCOM_CORE_CONFIGSERVICE_H
#define JJCOM_CORE_CONFIGSERVICE_H

#include <QObject>
#include <QString>
#include <QVariant>

namespace jjcom::core {

/// 基于 QSettings 的配置服务。模块只读写自己前缀下的键。
class ConfigService : public QObject {
    Q_OBJECT
public:
    explicit ConfigService(QObject *parent = nullptr);

    QVariant value(const QString &key, const QVariant &defaultValue = QVariant()) const;
    void setValue(const QString &key, const QVariant &value);

    /// 便捷方法：按前缀读取"modules/<module>/<key>"
    QVariant moduleValue(const QString &moduleId, const QString &key,
                         const QVariant &defaultValue = QVariant()) const;
    void setModuleValue(const QString &moduleId, const QString &key, const QVariant &value);
};

} // namespace jjcom::core

#endif
