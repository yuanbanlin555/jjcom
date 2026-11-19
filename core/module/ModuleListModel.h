#ifndef JJCOM_CORE_MODULELISTMODEL_H
#define JJCOM_CORE_MODULELISTMODEL_H

#include <QAbstractListModel>
#include <QList>
#include <QString>

namespace jjcom::core {

struct ModuleDescriptor {
    QString moduleId;
    QString displayName;
    QString iconText;
    int     order = 0;
};

class ModuleListModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        ModuleIdRole = Qt::UserRole + 1,
        DisplayNameRole,
        IconTextRole,
        OrderRole,
    };

    explicit ModuleListModel(QObject *parent = nullptr);

    void setModules(const QList<ModuleDescriptor> &modules);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

private:
    QList<ModuleDescriptor> m_modules;
};

} // namespace jjcom::core

#endif
