#include "core/communication/CommunicationDriverFactory.h"

namespace jjcom::core {

CommunicationDriverFactory::CommunicationDriverFactory(QObject *parent)
    : QObject(parent)
{
}

void CommunicationDriverFactory::registerDriver(const QString &type, Creator creator)
{
    m_creators.insert(type, std::move(creator));
}

ICommunicationDriver *CommunicationDriverFactory::create(const QString &type, QObject *parent) const
{
    auto it = m_creators.find(type);
    if (it == m_creators.end())
        return nullptr;
    return it.value()(parent);
}

QStringList CommunicationDriverFactory::availableTypes() const
{
    return m_creators.keys();
}

} // namespace jjcom::core
