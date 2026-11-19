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
class AppRouter : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString currentModuleId READ currentModuleId NOTIFY currentModuleIdChanged)
    Q_PROPERTY(QUrl pageSource READ pageSource NOTIFY pageSourceChanged)
    Q_PROPERTY(QString currentTitle READ currentTitle NOTIFY currentTitleChanged)
    Q_PROPERTY(QString currentSessionKey READ currentSessionKey NOTIFY currentSessionKeyChanged)
    Q_PROPERTY(jjcom::core::ModuleListModel* navigation READ navigation CONSTANT)
public:
    explicit AppRouter(jjcom::core::ModuleRegistry *registry, QObject *parent = nullptr);

    QString currentModuleId() const { return m_currentModuleId; }
    QUrl    pageSource() const { return m_pageSource; }
    QString currentTitle() const { return m_currentTitle; }
    QString currentSessionKey() const { return m_currentSessionKey; }
    jjcom::core::ModuleListModel *navigation() const;

    Q_INVOKABLE void openModule(const QString &moduleId);
    Q_INVOKABLE void setCurrentSessionKey(const QString &sessionKey);

signals:
    void currentModuleIdChanged(const QString &moduleId);
    void pageSourceChanged(const QUrl &source);
    void currentTitleChanged(const QString &title);
    void currentSessionKeyChanged(const QString &sessionKey);

private:
    jjcom::core::ModuleRegistry *m_registry;
    QString m_currentModuleId;
    QUrl    m_pageSource;
    QString m_currentTitle;
    QString m_currentSessionKey;
};

} // namespace jjcom::app

#endif
