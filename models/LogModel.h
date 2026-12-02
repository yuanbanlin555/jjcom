#ifndef JJCOM_MODELS_LOGMODEL_H
#define JJCOM_MODELS_LOGMODEL_H

#include <QAbstractListModel>
#include <QVector>

#include "core/logger/Logger.h"

namespace jjcom::models {

/// 日志列表模型：把 Logger 的 LogEntry 流接到 QML 的 ListView。
/// 它不在内存里存全量 —— Logger 自己的环形缓冲已经存了 5000 条，
/// 这里只保留最近 1000 条供界面显示，导出时另外直接问 Logger 要。
class LogModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        TimestampRole = Qt::UserRole + 1,   // model.timestamp，只有时分秒
        LevelRole,                          // model.level，整数 0/1/2/3，供筛选与配色
        LevelStrRole,                       // model.levelStr，"DEBUG"/"INFO"/"WARN"/"ERROR"
        CategoryRole,                       // model.category，"serial"
        MessageRole,                        // model.message
        FullTimeRole,      // 含日期，供导出使用（界面只显示时分秒，导出要完整）
    };

    explicit LogModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

public slots:
    void clear();   // 作为 slot：可以被 QML 直接调用（onClicked: model.clear()）

private slots:
    void onEntryAdded(const jjcom::core::LogEntry &entry);
    // 信号驱动的增量插入：新日志到一条就 beginInsertRows/endInsertRows 插一条，
    // 不是整表刷新，所以日志刷很快也不会卡

private:
    QVector<jjcom::core::LogEntry> m_entries;
    static constexpr int kMaxRows = 1000;   // 界面只留 1000 条，超了丢最早的
};

} // namespace jjcom::models

#endif
