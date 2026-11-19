#include "core/module/ModuleListModel.h"

#include <algorithm>

namespace jjcom::core {

ModuleListModel::ModuleListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

void ModuleListModel::setModules(const QList<ModuleDescriptor> &modules)
{
    beginResetModel();
    m_modules = modules;
    std::sort(m_modules.begin(), m_modules.end(),
              [](const ModuleDescriptor &a, const ModuleDescriptor &b) {
                  return a.order < b.order;
              });
    endResetModel();
}

int ModuleListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_modules.size();
}

QVariant ModuleListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_modules.size())
        return {};
    const auto &m = m_modules.at(index.row());
    switch (role) {
    case ModuleIdRole:    return m.moduleId;
    case DisplayNameRole: return m.displayName;
    case IconTextRole:    return m.iconText;
    case OrderRole:       return m.order;
    }
    return {};
}

QHash<int, QByteArray> ModuleListModel::roleNames() const
{
    return {
        {ModuleIdRole,    "moduleId"},
        {DisplayNameRole, "displayName"},
        {IconTextRole,    "iconText"},
        {OrderRole,       "order"},
    };
}

} // namespace jjcom::core
