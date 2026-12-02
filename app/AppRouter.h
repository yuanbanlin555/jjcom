#ifndef JJCOM_APP_APPROUTER_H
#define JJCOM_APP_APPROUTER_H

#include <QObject>
#include <QString>
#include <QUrl>
#include "core/module/ModuleListModel.h"

namespace jjcom::core {
class ModuleRegistry;
}

namespace jjcom::app {

/// 页面路由器。维护当前模块 id 与页面 URL。
/// QML 侧只有两句：侧边导航点一下 -> openModule(id)；AppShell 里的 Loader 绑 pageSource 自动换页。
/// 页面本身不自己跳转，跳转一律走这里，避免出现"谁都能改当前页"的混乱。
class AppRouter : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString currentModuleId READ currentModuleId NOTIFY currentModuleIdChanged)
    Q_PROPERTY(QUrl pageSource READ pageSource NOTIFY pageSourceChanged)          // QML Loader.source 绑它
    Q_PROPERTY(QString currentTitle READ currentTitle NOTIFY currentTitleChanged)  // 标题栏文字
    Q_PROPERTY(QString currentSessionKey READ currentSessionKey NOTIFY currentSessionKeyChanged)
    Q_PROPERTY(jjcom::core::ModuleListModel* navigation READ navigation CONSTANT) // 导航模型，不换对象所以 CONSTANT
public:
    explicit AppRouter(jjcom::core::ModuleRegistry *registry, QObject *parent = nullptr);

    QString currentModuleId() const { return m_currentModuleId; }
    QUrl    pageSource() const { return m_pageSource; }
    QString currentTitle() const { return m_currentTitle; }
    QString currentSessionKey() const { return m_currentSessionKey; }
    jjcom::core::ModuleListModel *navigation() const;   // 转调 registry，路由自己不拥有模型

    Q_INVOKABLE void openModule(const QString &moduleId);           // Q_INVOKABLE：QML 可直接调用
    Q_INVOKABLE void setCurrentSessionKey(const QString &sessionKey); // 记录"当前会话"，供状态栏等显示

signals:
    void currentModuleIdChanged(const QString &moduleId);
    void pageSourceChanged(const QUrl &source);
    void currentTitleChanged(const QString &title);
    void currentSessionKeyChanged(const QString &sessionKey);

private:
    jjcom::core::ModuleRegistry *m_registry;   // 借用，不拥有
    QString m_currentModuleId;
    QUrl    m_pageSource;
    QString m_currentTitle;
    QString m_currentSessionKey;
};

} // namespace jjcom::app

#endif
