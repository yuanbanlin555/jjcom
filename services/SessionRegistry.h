#ifndef JJCOM_SERVICES_SESSIONREGISTRY_H
#define JJCOM_SERVICES_SESSIONREGISTRY_H

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>

namespace jjcom::services {

/// 会话生命周期管理。阶段 6 起支持多会话：每会话对应一个模块内 ViewModel。
/// 会话 key 的格式是 "<moduleId>#<序号>"（如 serial#0、attitude#0），
/// 这个 key 同时也是 GlobalTrafficService 里的 driverKey，两块数据靠它对上。
class SessionRegistry : public QObject {
    Q_OBJECT
public:
    explicit SessionRegistry(QObject *parent = nullptr);

    /// 创建会话，返回 "<moduleId>#<index>"
    /// 序号在模块内自增，不回收（删了 serial#1 之后再建是 serial#2），避免重用 key 造成 UI 错位
    QString createSession(const QString &moduleId);
    void    destroySession(const QString &sessionKey);   // 同时从列表和 ViewModel 表里移除

    /// 绑定会话与其 ViewModel；会话销毁时自动解除。
    /// 存 QPointer：ViewModel 若先被 delete，这里会自动变空，不至于留下野指针
    void registerViewModel(const QString &sessionKey, QObject *viewModel);
    QObject *viewModel(const QString &sessionKey) const;

    QStringList sessions() const { return m_sessions; }   // 全模块所有会话 key

signals:
    void sessionCreated(const QString &sessionKey);
    void sessionDestroyed(const QString &sessionKey);

private:
    QStringList m_sessions;                              // 有序：key 按创建顺序排列
    QHash<QString, QPointer<QObject>> m_viewModels;      // key -> ViewModel（弱引用）
};

} // namespace jjcom::services

#endif
