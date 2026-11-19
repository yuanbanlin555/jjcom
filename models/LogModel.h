#ifndef JJCOM_MODELS_LOGMODEL_H
#define JJCOM_MODELS_LOGMODEL_H

#include <QAbstractListModel>
#include <QVector>

#include "core/logger/Logger.h"

namespace jjcom::models {

class LogModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        TimestampRole = Qt::UserRole + 1,
        LevelRole,
        LevelStrRole,
        CategoryRole,
        MessageRole,
        FullTimeRole,      // 含日期，供导出使用
    };

    explicit LogModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

public slots:
    void clear();

private slots:
    void onEntryAdded(const jjcom::core::LogEntry &entry);

private:
    QVector<jjcom::core::LogEntry> m_entries;
    static constexpr int kMaxRows = 1000;
};

} // namespace jjcom::models

#endif
