#ifndef JJCOM_SERVICES_SESSIONREGISTRY_H
#define JJCOM_SERVICES_SESSIONREGISTRY_H

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>

namespace jjcom::services {

/// 会话生命周期管理。阶段 6 起支持多会话：每会话对应一个模块内 ViewModel。
class SessionRegistry : public QObject {
    Q_OBJECT
public:
    explicit SessionRegistry(QObject *parent = nullptr);

    /// 创建会话，返回 "<moduleId>#<index>"
    QString createSession(const QString &moduleId);
    void    destroySession(const QString &sessionKey);

    /// 绑定会话与其 ViewModel；会话销毁时自动解除。
    void registerViewModel(const QString &sessionKey, QObject *viewModel);
    QObject *viewModel(const QString &sessionKey) const;

    QStringList sessions() const { return m_sessions; }

signals:
    void sessionCreated(const QString &sessionKey);
    void sessionDestroyed(const QString &sessionKey);

private:
    QStringList m_sessions;
    QHash<QString, QPointer<QObject>> m_viewModels;
};

} // namespace jjcom::services

#endif
