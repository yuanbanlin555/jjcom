#ifndef JJCOM_CORE_CONFIGSERVICE_H
#define JJCOM_CORE_CONFIGSERVICE_H

#include <QObject>
#include <QString>
#include <QVariant>

namespace jjcom::core {

/// 基于 QSettings 的配置服务。模块只读写自己前缀下的键。
/// 注意：现在有几个地方是"按需 new 一个临时 ConfigService"用的（如 ThemeService），
/// 因为 QSettings 本身就是轻量的，不需要长期持有连接。
class ConfigService : public QObject {
    Q_OBJECT
public:
    explicit ConfigService(QObject *parent = nullptr);

    // defaultValue 拿不到键时返回它；不给则返回无效 QVariant（调用方用 toBool()/toInt() 会得到默认值）
    QVariant value(const QString &key, const QVariant &defaultValue = QVariant()) const;
    void setValue(const QString &key, const QVariant &value);   // 写入并立即同步（QSettings 自己处理落盘时机）

    /// 便捷方法：按前缀读取"modules/<module>/<key>"
    /// 好处是各模块不会把键写串：串口存 modules/serial/baudRate，TCP 存 modules/tcp_client/host
    QVariant moduleValue(const QString &moduleId, const QString &key,
                         const QVariant &defaultValue = QVariant()) const;
    void setModuleValue(const QString &moduleId, const QString &key, const QVariant &value);
};

} // namespace jjcom::core

#endif
