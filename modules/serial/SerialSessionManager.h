#ifndef JJCOM_MODULES_SERIAL_SERIALSESSIONMANAGER_H
#define JJCOM_MODULES_SERIAL_SERIALSESSIONMANAGER_H

#include <memory>
#include <vector>

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

namespace jjcom::services {
class GlobalTrafficService;
class SessionRegistry;
}

namespace jjcom::core {
class ConfigService;
}

namespace jjcom::app {
class AppRouter;
}

namespace jjcom::modules::serial {

class SerialViewModel;

/// 串口多会话管理器（QML 单例 SerialSessions）。
/// 每个会话持有独立的 SerialViewModel / 驱动 / 收发记录与统计。
class SerialSessionManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList sessions READ sessions NOTIFY sessionsChanged)
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentIndexChanged)
    Q_PROPERTY(QObject *activeViewModel READ activeViewModel NOTIFY activeViewModelChanged)
    Q_PROPERTY(QString activeKey READ activeKey NOTIFY activeViewModelChanged)
public:
    SerialSessionManager(jjcom::services::GlobalTrafficService *traffic,
                         jjcom::core::ConfigService *config,
                         jjcom::services::SessionRegistry *sessions,
                         jjcom::app::AppRouter *router = nullptr,
                         QObject *parent = nullptr);
    ~SerialSessionManager() override;

    QVariantList sessions() const { return m_sessions; }
    int          currentIndex() const { return m_currentIndex; }
    QObject     *activeViewModel() const;
    QString      activeKey() const;

    Q_INVOKABLE void createSession();
    Q_INVOKABLE void closeSession(int index);
    Q_INVOKABLE void setCurrentIndex(int index);
    Q_INVOKABLE void renameSession(int index, const QString &title);

signals:
    void sessionsChanged();
    void currentIndexChanged();
    void activeViewModelChanged();

private:
    void  rebuildSessionList();
    void  setCurrentIndexInternal(int index);
    SerialViewModel *vmAt(int index) const;

    jjcom::services::GlobalTrafficService *m_traffic = nullptr;
    jjcom::core::ConfigService            *m_config = nullptr;
    jjcom::services::SessionRegistry      *m_registry = nullptr;
    jjcom::app::AppRouter                 *m_router = nullptr;

    std::vector<std::unique_ptr<SerialViewModel>> m_viewModels;
    QStringList  m_titles;
    QVariantList m_sessions;
    int          m_currentIndex = -1;
    int          m_titleSeq = 0;
};

} // namespace jjcom::modules::serial

#endif
