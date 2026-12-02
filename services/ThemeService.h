#ifndef JJCOM_SERVICES_THEMESERVICE_H
#define JJCOM_SERVICES_THEMESERVICE_H

#include <QObject>

namespace jjcom::services {

/// 主题状态服务。整个"深/浅色切换"的源头就是这里的 m_dark 一个 bool。
/// QML 里能写 ThemeService.dark，是因为 QmlTypeRegistration.cpp 把它注册成了
/// uri "jjcom.core" 下的单例；它的属性定义在 C++，QML 里自然"查不到变量声明"。
///
/// 完整链路（点一下太阳/月亮按钮之后发生了什么）：
///   QML: ThemeService.dark = !ThemeService.dark
///     -> C++ setDark()                （WRITE 属性走 setter）
///     -> 写入配置 core/themeDark      （下次启动还是这个主题）
///     -> emit darkChanged()
///     -> QML 里 Theme.dark 的绑定重算 （Theme.qml 写着 dark: ThemeService.dark）
///     -> 所有 Theme.xxx 颜色表达式重算（它们全是 readonly 绑定）
///     -> 控件颜色跟着变；Canvas 那类手绘图靠 onDarkChanged 里 requestPaint() 重画
class ThemeService : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool dark READ dark WRITE setDark NOTIFY darkChanged)
    // READ=取值函数 WRITE=赋值函数 NOTIFY=变化信号。三者缺一，
    // QML 侧就或者读不到、或者改不了、或者改了界面不刷新
public:
    explicit ThemeService(QObject *parent = nullptr);

    bool dark() const { return m_dark; }
    void setDark(bool dark);

signals:
    void darkChanged(bool dark);   // 必须发，否则 QML 绑定不会重算

private:
    bool m_dark = true;   // 默认深色；构造时会被配置覆盖
};

} // namespace jjcom::services

#endif
