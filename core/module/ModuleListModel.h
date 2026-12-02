#ifndef JJCOM_CORE_MODULELISTMODEL_H
#define JJCOM_CORE_MODULELISTMODEL_H

#include <QAbstractListModel>
#include <QList>
#include <QString>

namespace jjcom::core {

struct ModuleDescriptor {
    QString moduleId;      // "serial"
    QString displayName;   // "串口助手"
    QString iconText;      // 图标字符
    int     order = 0;     // 排序权重
};

/// 侧边导航的数据模型。QAbstractListModel 的固定四件套：
/// rowCount() 给行数、data() 按 (行, 角色) 给值、roleNames() 把角色编号映射成 QML 能用的名字、
/// 改数据前后必须 begin/endResetModel（或 insert/remove 系列），否则视图不会刷新。
class ModuleListModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        // 必须从 Qt::UserRole + 1 开始：小整数被 Qt 内置角色（display 等）占用了
        ModuleIdRole = Qt::UserRole + 1,
        DisplayNameRole,
        IconTextRole,
        OrderRole,
    };

    explicit ModuleListModel(QObject *parent = nullptr);

    void setModules(const QList<ModuleDescriptor> &modules);   // 整批替换（内部会按 order 排序）

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;   // QML delegate 里能写 model.displayName 全靠这函数

private:
    QList<ModuleDescriptor> m_modules;
};

} // namespace jjcom::core

#endif
