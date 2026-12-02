#ifndef JJCOM_CORE_COMMUNICATIONDRIVERFACTORY_H
#define JJCOM_CORE_COMMUNICATIONDRIVERFACTORY_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QHash>
#include <functional>

#include "core/interfaces/ICommunicationDriver.h"

namespace jjcom::core {

/// 驱动工厂：按类型字符串造驱动实例。
/// 解掉了"模块必须知道具体驱动类"的耦合 —— 串口模块只说"给我个 serial"，不 include SerialDriver。
/// 注册发生在各模块的 initialize() 里（SerialModule 注册 "serial"，UdpModule 注册 "udp"）。
class CommunicationDriverFactory : public QObject {
    Q_OBJECT
public:
    // 工厂函数：参数是 parent，返回新建的驱动。用 std::function 而非函数指针，
    // 这样可以传 lambda（捕获需要的依赖，比如 shared_ptr 的线程池）
    using Creator = std::function<ICommunicationDriver *(QObject *)>;

    explicit CommunicationDriverFactory(QObject *parent = nullptr);

    void registerDriver(const QString &type, Creator creator);                 // 同 type 重复注册会覆盖
    ICommunicationDriver *create(const QString &type, QObject *parent) const;  // 未知 type 返回 nullptr
    QStringList availableTypes() const;                                        // 用于界面下拉/调试

private:
    QHash<QString, Creator> m_creators;
};

} // namespace jjcom::core

#endif
