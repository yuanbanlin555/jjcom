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
///
/// 这就是 SerialPage.qml 里 `SerialSessions.activeViewModel` 的来源：
///   sessions          -> 标签栏数据（[{key,title,index}, ...]）
///   currentIndex      -> 当前是第几个标签
///   activeViewModel   -> 当前标签对应的 ViewModel（页面所有控件都绑它）
///   activeKey         -> "serial#0"，显示在标签栏右侧、也是监控页的 driverKey
///
/// 关键点：activeViewModel 返回的指针会随切标签而变，甚至短暂为 null
/// （关掉最后一个会话时先发信号、后补新会话），所以 QML 侧必须写 vm ? ... : 默认值。
class SerialSessionManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList sessions READ sessions NOTIFY sessionsChanged)
    // QVariantList 里装的是 QVariantMap{key,title,index}，QML 里当数组用：sessions[i].title
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentIndexChanged)
    Q_PROPERTY(QObject *activeViewModel READ activeViewModel NOTIFY activeViewModelChanged)
    // 类型是 QObject*：QML 侧不认识 SerialViewModel 这个 C++ 类，只能用通用指针 + var 接住
    Q_PROPERTY(QString activeKey READ activeKey NOTIFY activeViewModelChanged)
    // 和 activeViewModel 共用一个 NOTIFY：两者永远同时变化，没必要发两次信号
public:
    // traffic/config/registry 都是借用（不拥有）；router 用来把当前 key 同步给状态栏
    SerialSessionManager(jjcom::services::GlobalTrafficService *traffic,
                         jjcom::core::ConfigService *config,
                         jjcom::services::SessionRegistry *sessions,
                         jjcom::app::AppRouter *router = nullptr,
                         QObject *parent = nullptr);
    ~SerialSessionManager() override;   // 析构里会注销所有会话（registry->destroySession）

    QVariantList sessions() const { return m_sessions; }
    int          currentIndex() const { return m_currentIndex; }
    QObject     *activeViewModel() const;   // 内部就一句 vmAt(m_currentIndex)，越界返回 nullptr
    QString      activeKey() const;

    Q_INVOKABLE void createSession();                       // 新建标签：造 ViewModel + 切到它
    Q_INVOKABLE void closeSession(int index);               // 关标签：处理"关的是当前页"的索引修正
    Q_INVOKABLE void setCurrentIndex(int index);            // 点标签切换
    Q_INVOKABLE void renameSession(int index, const QString &title);   // 右键重命名

signals:
    void sessionsChanged();           // 标签列表变了（增/删/改名）
    void currentIndexChanged();       // 当前标签换了
    void activeViewModelChanged();    // 当前 ViewModel 换了 —— QML 里 vm 的绑定就靠它刷新

private:
    void  rebuildSessionList();            // 由 titles/vm 重建 sessions 数组
    void  setCurrentIndexInternal(int index);   // 内部版：允许设 -1（无会话时）
    SerialViewModel *vmAt(int index) const;

    jjcom::services::GlobalTrafficService *m_traffic = nullptr;
    jjcom::core::ConfigService            *m_config = nullptr;
    jjcom::services::SessionRegistry      *m_registry = nullptr;
    jjcom::app::AppRouter                 *m_router = nullptr;

    // unique_ptr 数组 = 真正的所有权所在。push_back(std::move(vm)) 之后，
    // 对象地址不变（堆上），所以 QML 拿到的指针在数组扩容后依然有效
    std::vector<std::unique_ptr<SerialViewModel>> m_viewModels;
    QStringList  m_titles;          // 与 m_viewModels 下标严格对齐
    QVariantList m_sessions;        // 给 QML 的只读快照，改数据后要整体重建
    int          m_currentIndex = -1;   // -1 = 当前没有会话（初始状态 / 刚关完最后一个）
    int          m_titleSeq = 0;        // 只用于生成默认名"串口 N"，不回收
};

} // namespace jjcom::modules::serial

#endif
