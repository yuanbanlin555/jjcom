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
class ProtocolRegistry {
public:
    using Creator = std::function<std::unique_ptr<IProtocolParser>()>;

    static ProtocolRegistry &instance();

    void registerParser(const QString &id, Creator creator);
    std::unique_ptr<IProtocolParser> create(const QString &id) const;

    QStringList parserIds() const;
    QString     parserName(const QString &id) const;

private:
    ProtocolRegistry();

    QHash<QString, Creator> m_creators;
};

} // namespace jjcom::core

#endif
