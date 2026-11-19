#ifndef JJCOM_MODELS_LOGFILTERPROXYMODEL_H
#define JJCOM_MODELS_LOGFILTERPROXYMODEL_H

#include <QSortFilterProxyModel>
#include <QString>

namespace jjcom::models {

/// 日志过滤代理：按最低级别 + 关键字（类别/级别/内容）过滤 LogModel。
/// 过滤规则变化时由 QSortFilterProxyModel 自动重新筛选。
class LogFilterProxyModel : public QSortFilterProxyModel {
    Q_OBJECT
public:
    explicit LogFilterProxyModel(QObject *parent = nullptr);

    /// -1 表示不过滤级别；0=DEBUG 1=INFO 2=WARN 3=ERROR，只显示 >= minLevel 的记录
    int minLevel() const { return m_minLevel; }
    void setMinLevel(int level);

    QString keyword() const { return m_keyword; }
    void setKeyword(const QString &keyword);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    int     m_minLevel = -1;
    QString m_keyword;
};

} // namespace jjcom::models

#endif
