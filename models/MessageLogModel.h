#ifndef JJCOM_MODELS_MESSAGELOGMODEL_H
#define JJCOM_MODELS_MESSAGELOGMODEL_H

#include <QAbstractListModel>
#include <QByteArray>
#include <QDateTime>
#include <QString>

#include <deque>

namespace jjcom::models {

/// 通用收发记录模型：统一展示 RX/TX 数据、时间戳与字节数，供所有通信模块复用
/// （串口/TCP/UDP 三个页面用的是同一套 MessageLogPanel + 这个模型）。
class MessageLogModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Role {
        // 角色从 Qt::UserRole+1 起；下面的 roleNames() 把它们映射成 QML 里的 model.xxx
        TimeRole = Qt::UserRole + 1,   // model.time，格式化好的时间串
        IsRxRole,                      // model.isRx，决定气泡左右/配色
        TextRole,                      // model.text，当前 hex 模式对应的显示文本
        SizeRole,                      // model.size，字节数
        SourceRole,                    // model.source，TCP 服务端标记来源客户端
        HexTextRole,        // 固定输出大写 HEX，供双视图使用（与 hexMode 无关）
        AsciiTextRole       // 固定输出可打印 ASCII，不可打印字节显示为 '.'
    };

    explicit MessageLogModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // 追加一条收发记录；source 为发送方标识（如 TCP 服务端的客户端地址），可为空
    void appendEntry(bool isRx, const QByteArray &payload, const QString &source = QString());
    void setHexMode(bool hex);      // 切换 HEX 显示并刷新全部记录（发 dataChanged 让整列表重画）
    void clear();                   // 清空全部记录

private:
    struct Entry {
        QDateTime  time;
        QByteArray payload;   // 存原始字节，不存格式化后的字符串 —— HEX/ASCII 两种显示随时能切
        QString    source;
        bool       isRx;
    };

    std::deque<Entry> m_entries;   // 两端操作均为 O(1)，避免满额后逐条前移
                                   // 用 deque 而不是 QVector：只从尾部加、从头部删，正合适
    bool              m_hexMode = false;

    static QString toAsciiDump(const QByteArray &data);  // 字节流转可打印 ASCII，非打印字节转 '.'

    static constexpr int kMaxEntries = 2000;  // 最多保留的记录条数，超了从头部丢
};

} // namespace jjcom::models

#endif
