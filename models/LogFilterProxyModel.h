#ifndef JJCOM_MODELS_LOGFILTERPROXYMODEL_H
#define JJCOM_MODELS_LOGFILTERPROXYMODEL_H

#include <QSortFilterProxyModel>
#include <QString>

namespace jjcom::models {

/// 日志过滤代理：按最低级别 + 关键字（类别/级别/内容）过滤 LogModel。
/// 过滤规则变化时由 QSortFilterProxyModel 自动重新筛选。
///
/// 代理模型的价值：视图绑定的是代理，不是源模型。
/// 源模型（LogModel）继续全量收日志，界面只显示过滤后的那部分，
/// 改过滤条件不需要重新灌数据 —— 这是 QML 里做筛选的标准套路。
class LogFilterProxyModel : public QSortFilterProxyModel {
    Q_OBJECT
public:
    explicit LogFilterProxyModel(QObject *parent = nullptr);

    /// -1 表示不过滤级别；0=DEBUG 1=INFO 2=WARN 3=ERROR，只显示 >= minLevel 的记录
    /// 注意是"至少这个级别"，所以设成 2 会同时显示 WARN 和 ERROR
    int minLevel() const { return m_minLevel; }
    void setMinLevel(int level);

    QString keyword() const { return m_keyword; }
    void setKeyword(const QString &keyword);   // 匹配类别/级别/内容三个字段，任一命中即保留

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    // 唯一要重写的函数：返回 true 表示这行留下。
    // 基类在 setMinLevel/setKeyword 后会自动调 invalidateFilter 重新逐行问一遍

private:
    int     m_minLevel = -1;   // 默认不过滤
    QString m_keyword;         // 空串 = 不过滤关键字
};

} // namespace jjcom::models

#endif
