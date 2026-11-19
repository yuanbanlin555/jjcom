#ifndef JJCOM_CORE_COMMUNICATIONDRIVERFACTORY_H
#define JJCOM_CORE_COMMUNICATIONDRIVERFACTORY_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QHash>
#include <functional>

#include "core/interfaces/ICommunicationDriver.h"

namespace jjcom::core {

class CommunicationDriverFactory : public QObject {
    Q_OBJECT
public:
    using Creator = std::function<ICommunicationDriver *(QObject *)>;

    explicit CommunicationDriverFactory(QObject *parent = nullptr);

    void registerDriver(const QString &type, Creator creator);
    ICommunicationDriver *create(const QString &type, QObject *parent) const;
    QStringList availableTypes() const;

private:
    QHash<QString, Creator> m_creators;
};

} // namespace jjcom::core

#endif
