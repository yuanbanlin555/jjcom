#ifndef JJCOM_CORE_PROTOCOL_PROTOCOLREGISTRY_H
#define JJCOM_CORE_PROTOCOL_PROTOCOLREGISTRY_H

#include <functional>
#include <memory>

#include <QHash>
#include <QString>
#include <QStringList>

#include "core/protocol/IProtocolParser.h"

namespace jjcom::core {

/// 协议解析器注册表。新增协议只需调用 registerParser()，既有模块无需改动。
/// 和 CommunicationDriverFactory 是同一套思路：按 id 字符串造对象，调用方不认识具体解析器类。
class ProtocolRegistry {
public:
    // 返回 unique_ptr：解析器是有状态的，调用方持有生命周期，用完自动销毁
    using Creator = std::function<std::unique_ptr<IProtocolParser>()>;

    static ProtocolRegistry &instance();   // 全局单例（函数内静态，见 .cpp）

    void registerParser(const QString &id, Creator creator);              // 内置解析器在启动时注册
    std::unique_ptr<IProtocolParser> create(const QString &id) const;     // 未知 id 返回空指针

    QStringList parserIds() const;                     // 按注册顺序列出，用于下拉框
    QString     parserName(const QString &id) const;   // 取显示名（会临时 create 一个来问）

private:
    ProtocolRegistry();   // 私有构造：只能通过 instance() 拿
    // 没有 Q_OBJECT、不是 QObject —— 这就是为什么它没被注册成 QML 类型，
    // QML 侧用的是 ProtocolViewModel 这个 ViewModel 包装

    QHash<QString, Creator> m_creators;
};

} // namespace jjcom::core

#endif
