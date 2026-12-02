#include "core/module/ModuleListModel.h"

#include <algorithm>

namespace jjcom::core {

ModuleListModel::ModuleListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

void ModuleListModel::setModules(const QList<ModuleDescriptor> &modules)
{
    // beginResetModel/endResetModel 必须成对出现，中间改数据。
    // 缺了它们，ListView 不知道数据变了，界面会停在旧内容上
    beginResetModel();
    m_modules = modules;
    std::sort(m_modules.begin(), m_modules.end(),
              [](const ModuleDescriptor &a, const ModuleDescriptor &b) {
                  return a.order < b.order;      // order 小的排前面
              });
    endResetModel();
}

int ModuleListModel::rowCount(const QModelIndex &parent) const
{
    // 列表模型没有子层级：parent 有效说明有人在查"某个节点的子项"，直接回答 0
    return parent.isValid() ? 0 : m_modules.size();
}

QVariant ModuleListModel::data(const QModelIndex &index, int role) const
{
    // 防御越界：视图在某些时序下（重置过程中）会带着失效 index 来取值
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
    // C++ 到 QML 的唯一通道：这里把 257/258/... 映射成 "moduleId"/"displayName"，
    // QML 的 delegate 才能写 model.moduleId。不实现这个函数，QML 侧拿不到任何自定义字段
    return {
        {ModuleIdRole,    "moduleId"},
        {DisplayNameRole, "displayName"},
        {IconTextRole,    "iconText"},
        {OrderRole,       "order"},
    };
}

} // namespace jjcom::core
