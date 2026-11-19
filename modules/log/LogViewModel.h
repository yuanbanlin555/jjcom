#ifndef JJCOM_MODULES_LOG_LOGVIEWMODEL_H
#define JJCOM_MODULES_LOG_LOGVIEWMODEL_H

#include <QObject>
#include <QString>
#include <QUrl>

#include "models/LogFilterProxyModel.h"
#include "models/LogModel.h"

namespace jjcom::modules::log {

/// 日志页 ViewModel：暴露过滤后的模型，并提供级别/关键字过滤与导出。
class LogViewModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(jjcom::models::LogFilterProxyModel *model READ model CONSTANT)
    Q_PROPERTY(int minLevel READ minLevel WRITE setMinLevel NOTIFY minLevelChanged)
    Q_PROPERTY(QString keyword READ keyword WRITE setKeyword NOTIFY keywordChanged)
    Q_PROPERTY(int visibleCount READ visibleCount NOTIFY visibleCountChanged)
    Q_PROPERTY(QString exportMessage READ exportMessage NOTIFY exportMessageChanged)
public:
    explicit LogViewModel(QObject *parent = nullptr);

    jjcom::models::LogFilterProxyModel *model() { return &m_proxy; }

    int minLevel() const { return m_proxy.minLevel(); }
    void setMinLevel(int level);

    QString keyword() const { return m_proxy.keyword(); }
    void setKeyword(const QString &keyword);

    int visibleCount() const { return m_proxy.rowCount(); }

    QString exportMessage() const { return m_exportMessage; }

    Q_INVOKABLE void clear();
    Q_INVOKABLE void clearExportMessage();
    /// 导出当前过滤结果：按扩展名写 CSV 或 TXT（UTF-8）
    Q_INVOKABLE bool exportToFile(const QUrl &url);

signals:
    void minLevelChanged();
    void keywordChanged();
    void visibleCountChanged();
    void exportMessageChanged();

private:
    void setExportMessage(const QString &message);

    jjcom::models::LogModel           m_model;
    jjcom::models::LogFilterProxyModel m_proxy;
    QString m_exportMessage;
};

} // namespace jjcom::modules::log

#endif
