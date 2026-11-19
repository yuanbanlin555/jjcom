#include "core/protocol/ProtocolRegistry.h"

#include "core/protocol/BuiltinParsers.h"

namespace jjcom::core {

ProtocolRegistry &ProtocolRegistry::instance()
{
    static ProtocolRegistry registry;
    return registry;
}

ProtocolRegistry::ProtocolRegistry()
{
    registerParser(QStringLiteral("text_line"),
                   [] { return std::make_unique<TextLineParser>(); });
    registerParser(QStringLiteral("magic_length"),
                   [] { return std::make_unique<MagicLengthParser>(); });
    registerParser(QStringLiteral("fixed_length"),
                   [] { return std::make_unique<FixedLengthParser>(); });
}

void ProtocolRegistry::registerParser(const QString &id, Creator creator)
{
    if (id.isEmpty() || !creator)
        return;
    m_creators.insert(id, std::move(creator));
}

std::unique_ptr<IProtocolParser> ProtocolRegistry::create(const QString &id) const
{
    auto it = m_creators.find(id);
    if (it == m_creators.end())
        return nullptr;
    return it.value()();
}

QStringList ProtocolRegistry::parserIds() const
{
    return m_creators.keys();
}

QString ProtocolRegistry::parserName(const QString &id) const
{
    auto parser = create(id);
    return parser ? parser->displayName() : id;
}

} // namespace jjcom::core
