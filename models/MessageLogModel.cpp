#include "models/MessageLogModel.h"

namespace jjcom::models {

MessageLogModel::MessageLogModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int MessageLogModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_entries.size());
}

QVariant MessageLogModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0
        || index.row() >= static_cast<int>(m_entries.size()))
        return {};

    const Entry &entry = m_entries.at(index.row());
    switch (role) {
    case TimeRole:
        return entry.time.toString(QStringLiteral("HH:mm:ss.zzz"));
    case IsRxRole:
        return entry.isRx;
    case TextRole:
        return m_hexMode ? QString::fromLatin1(entry.payload.toHex(' ').toUpper())
                         : QString::fromUtf8(entry.payload);
    case SizeRole:
        return entry.payload.size();
    case SourceRole:
        return entry.source;
    case HexTextRole:
        return QString::fromLatin1(entry.payload.toHex(' ').toUpper());
    case AsciiTextRole:
        return toAsciiDump(entry.payload);
    default:
        return {};
    }
}

QHash<int, QByteArray> MessageLogModel::roleNames() const
{
    return {
        {TimeRole, "time"},
        {IsRxRole, "isRx"},
        {TextRole, "text"},
        {SizeRole, "size"},
        {SourceRole, "source"},
        {HexTextRole, "hexText"},
        {AsciiTextRole, "asciiText"}
    };
}

void MessageLogModel::appendEntry(bool isRx, const QByteArray &payload, const QString &source)
{
    if (payload.isEmpty())
        return;

    // 超出上限时丢弃最旧的一条，避免内存无限增长
    if (static_cast<int>(m_entries.size()) >= kMaxEntries) {
        beginRemoveRows(QModelIndex(), 0, 0);
        m_entries.pop_front();
        endRemoveRows();
    }

    const int row = static_cast<int>(m_entries.size());
    beginInsertRows(QModelIndex(), row, row);
    m_entries.push_back(Entry{QDateTime::currentDateTime(), payload, source, isRx});
    endInsertRows();
}

void MessageLogModel::setHexMode(bool hex)
{
    if (m_hexMode == hex)
        return;
    m_hexMode = hex;
    if (!m_entries.empty())
        emit dataChanged(index(0, 0), index(static_cast<int>(m_entries.size()) - 1, 0), {TextRole});
}

void MessageLogModel::clear()
{
    if (m_entries.empty())
        return;
    beginResetModel();
    m_entries.clear();
    endResetModel();
}

QString MessageLogModel::toAsciiDump(const QByteArray &data)
{
    QString out;
    out.reserve(data.size());
    for (const char ch : data) {
        const uchar uc = static_cast<uchar>(ch);
        out.append((uc >= 0x20 && uc <= 0x7E) ? QChar(uc) : QChar('.'));
    }
    return out;
}

} // namespace jjcom::models
