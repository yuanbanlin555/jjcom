#include "modules/log/LogViewModel.h"

#include <QFile>
#include <QFileInfo>
#include <QStringConverter>
#include <QTextStream>
#include <QModelIndex>

namespace jjcom::modules::log {

namespace {

/// CSV 字段转义：含逗号/引号/换行的字段加引号，内部引号双写
QString csvField(const QString &text)
{
    QString escaped = text;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QStringLiteral("\"") + escaped + QStringLiteral("\"");
}

} // namespace

LogViewModel::LogViewModel(QObject *parent)
    : QObject(parent)
{
    m_proxy.setSourceModel(&m_model);

    connect(&m_proxy, &QAbstractItemModel::rowsInserted, this, &LogViewModel::visibleCountChanged);
    connect(&m_proxy, &QAbstractItemModel::rowsRemoved, this, &LogViewModel::visibleCountChanged);
    connect(&m_proxy, &QAbstractItemModel::modelReset, this, &LogViewModel::visibleCountChanged);
    connect(&m_proxy, &QAbstractItemModel::layoutChanged, this, &LogViewModel::visibleCountChanged);
}

void LogViewModel::setMinLevel(int level)
{
    if (m_proxy.minLevel() == level)
        return;
    m_proxy.setMinLevel(level);
    emit minLevelChanged();
    emit visibleCountChanged();
}

void LogViewModel::setKeyword(const QString &keyword)
{
    if (m_proxy.keyword() == keyword)
        return;
    m_proxy.setKeyword(keyword);
    emit keywordChanged();
    emit visibleCountChanged();
}

void LogViewModel::clear()
{
    m_model.clear();
}

void LogViewModel::clearExportMessage()
{
    setExportMessage(QString());
}

void LogViewModel::setExportMessage(const QString &message)
{
    if (m_exportMessage == message)
        return;
    m_exportMessage = message;
    emit exportMessageChanged();
}

bool LogViewModel::exportToFile(const QUrl &url)
{
    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    if (path.isEmpty()) {
        setExportMessage(QStringLiteral("导出失败：未选择文件"));
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        setExportMessage(QStringLiteral("导出失败：%1").arg(file.errorString()));
        return false;
    }

    const bool csv = path.endsWith(QLatin1String(".csv"), Qt::CaseInsensitive);
    if (csv)
        file.write("\xEF\xBB\xBF");   // BOM，保证 Excel 正确识别 UTF-8 中文

    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);

    if (csv)
        stream << QStringLiteral("时间,级别,类别,内容\n");

    const int rows = m_proxy.rowCount();
    for (int row = 0; row < rows; ++row) {
        const QModelIndex index = m_proxy.index(row, 0);
        const QString time = index.data(jjcom::models::LogModel::FullTimeRole).toString();
        const QString level = index.data(jjcom::models::LogModel::LevelStrRole).toString();
        const QString category = index.data(jjcom::models::LogModel::CategoryRole).toString();
        const QString message = index.data(jjcom::models::LogModel::MessageRole).toString();

        if (csv) {
            stream << csvField(time) << ',' << csvField(level) << ','
                   << csvField(category) << ',' << csvField(message) << '\n';
        } else {
            stream << time << '\t' << level << '\t' << category << '\t' << message << '\n';
        }
    }

    stream.flush();
    file.close();

    setExportMessage(QStringLiteral("已导出 %1 条日志到 %2")
                         .arg(rows)
                         .arg(QFileInfo(path).fileName()));
    return true;
}

} // namespace jjcom::modules::log
