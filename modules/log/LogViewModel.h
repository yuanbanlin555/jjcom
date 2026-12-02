#ifndef JJCOM_MODULES_LOG_LOGVIEWMODEL_H
#define JJCOM_MODULES_LOG_LOGVIEWMODEL_H

#include <QObject>
#include <QString>
#include <QUrl>

#include "models/LogFilterProxyModel.h"
#include "models/LogModel.h"

namespace jjcom::modules::log {

/// 日志页 ViewModel：暴露过滤后的模型，并提供级别/关键字过滤与导出。
/// QML 里用的 LogViewModel.model 其实是过滤代理，不是原始模型 ——
/// 所以列表只显示过滤后的行，但导出的也是过滤后的那批（一致）。
class LogViewModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(jjcom::models::LogFilterProxyModel *model READ model CONSTANT)
    // CONSTANT：模型对象本身永远不换（换的是里面的内容），所以视图只需绑定一次
    Q_PROPERTY(int minLevel READ minLevel WRITE setMinLevel NOTIFY minLevelChanged)   // -1 = 全部
    Q_PROPERTY(QString keyword READ keyword WRITE setKeyword NOTIFY keywordChanged)    // 空串 = 不过滤
    Q_PROPERTY(int visibleCount READ visibleCount NOTIFY visibleCountChanged)          // "共 N 条"
    Q_PROPERTY(QString exportMessage READ exportMessage NOTIFY exportMessageChanged)   // 导出结果提示，3.5s 后自动清
public:
    explicit LogViewModel(QObject *parent = nullptr);

    jjcom::models::LogFilterProxyModel *model() { return &m_proxy; }   // 暴露的是代理

    int minLevel() const { return m_proxy.minLevel(); }     // 直接转调代理，不另存一份
    void setMinLevel(int level);

    QString keyword() const { return m_proxy.keyword(); }
    void setKeyword(const QString &keyword);

    int visibleCount() const { return m_proxy.rowCount(); } // 过滤后的行数（不是源模型总数）

    QString exportMessage() const { return m_exportMessage; }   // 空串表示没有提示要显示

    Q_INVOKABLE void clear();                 // 清空源模型（不是清过滤条件）
    Q_INVOKABLE void clearExportMessage();    // QML 的 3.5 秒定时器到点调这个把提示收起来
    /// 导出当前过滤结果：按扩展名写 CSV 或 TXT（UTF-8）
    /// url 来自 FileDialog.selectedFile，是 file:// 形式，内部要 toLocalFile 才能当路径用
    Q_INVOKABLE bool exportToFile(const QUrl &url);

signals:
    // 四个信号对应四个 QML 绑定；注意 minLevel/keyword 变的时候 visibleCount 也要跟着发，
    // 否则"共 N 条"不会更新（代理行数变了但视图不知道）
    void minLevelChanged();
    void keywordChanged();
    void visibleCountChanged();
    void exportMessageChanged();

private:
    void setExportMessage(const QString &message);   // 统一入口：改值 + 发信号

    jjcom::models::LogModel           m_model;   // 源：全量接收 Logger 的新日志
    jjcom::models::LogFilterProxyModel m_proxy;  // 代理：按级别/关键字筛，源是上面的 m_model
    QString m_exportMessage;
};

} // namespace jjcom::modules::log

#endif
