#include "models/LogModel.h"

#include <QDateTime>

namespace jjcom::models {

LogModel::LogModel(QObject *parent)
    : QAbstractListModel(parent)
{
    connect(&jjcom::core::Logger::instance(), &jjcom::core::Logger::entryAdded,
            this, &LogModel::onEntryAdded, Qt::QueuedConnection);
    // 加载已存在的日志
    const auto existing = jjcom::core::Logger::instance().recentEntries();
    for (const auto &e : existing)
        onEntryAdded(e);
}

int LogModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

QVariant LogModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size())
        return {};
    const auto &e = m_entries.at(index.row());
    switch (role) {
    case TimestampRole:
        return QDateTime::fromMSecsSinceEpoch(e.timestampMs)
                   .toString(QStringLiteral("hh:mm:ss.zzz"));
    case LevelRole:
        return static_cast<int>(e.level);
    case LevelStrRole:
        return jjcom::core::Logger::levelToString(e.level);
    case CategoryRole:
        return e.category;
    case MessageRole:
        return e.message;
    case FullTimeRole:
        return QDateTime::fromMSecsSinceEpoch(e.timestampMs)
            .toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"));
    }
    return {};
}

QHash<int, QByteArray> LogModel::roleNames() const
{
    return {
        {TimestampRole, "timestamp"},
        {LevelRole,     "level"},
        {LevelStrRole,  "levelStr"},
        {CategoryRole,  "category"},
        {MessageRole,   "message"},
        {FullTimeRole,  "fullTime"},
    };
}

void LogModel::clear()
{
    beginResetModel();
    m_entries.clear();
    endResetModel();
}

void LogModel::onEntryAdded(const jjcom::core::LogEntry &entry)
{
    if (m_entries.size() >= kMaxRows) {
        beginRemoveRows({}, 0, 0);
        m_entries.removeFirst();
        endRemoveRows();
    }
    beginInsertRows({}, m_entries.size(), m_entries.size());
    m_entries.append(entry);
    endInsertRows();
}

} // namespace jjcom::models
