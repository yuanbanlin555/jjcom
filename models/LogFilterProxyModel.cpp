#include "models/LogFilterProxyModel.h"
#include "models/LogModel.h"

namespace jjcom::models {

LogFilterProxyModel::LogFilterProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
    setFilterCaseSensitivity(Qt::CaseInsensitive);
}

void LogFilterProxyModel::setMinLevel(int level)
{
    const int normalized = (level < 0) ? -1 : qBound(0, level, 3);
    if (m_minLevel == normalized)
        return;
    m_minLevel = normalized;
    invalidateFilter();
}

void LogFilterProxyModel::setKeyword(const QString &keyword)
{
    const QString trimmed = keyword.trimmed();
    if (m_keyword == trimmed)
        return;
    m_keyword = trimmed;
    invalidateFilter();
}

bool LogFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    if (!sourceModel())
        return false;

    const QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
    if (!index.isValid())
        return false;

    if (m_minLevel >= 0) {
        const int level = index.data(LogModel::LevelRole).toInt();
        if (level < m_minLevel)
            return false;
    }

    if (!m_keyword.isEmpty()) {
        const QString message = index.data(LogModel::MessageRole).toString();
        const QString category = index.data(LogModel::CategoryRole).toString();
        const QString levelText = index.data(LogModel::LevelStrRole).toString();
        if (!message.contains(m_keyword, Qt::CaseInsensitive)
            && !category.contains(m_keyword, Qt::CaseInsensitive)
            && !levelText.contains(m_keyword, Qt::CaseInsensitive))
            return false;
    }

    return true;
}

} // namespace jjcom::models
