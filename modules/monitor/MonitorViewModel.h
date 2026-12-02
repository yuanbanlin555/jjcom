#ifndef JJCOM_MODULES_MONITOR_MONITORVIEWMODEL_H
#define JJCOM_MODULES_MONITOR_MONITORVIEWMODEL_H

#include <QHash>
#include <QElapsedTimer>
#include <QList>
#include <QSet>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

class QTimer;

namespace jjcom::services {
class GlobalTrafficService;
}

namespace jjcom::modules::monitor {

/// 数据监控页 ViewModel：订阅 GlobalTrafficService 的多 driverKey 流量，
/// 统计收发字节/包数/状态，并维护最近 60 秒的速率序列供 QML Canvas 绘图。
/// （窗口现在是 30 秒，见下面 kWindowSeconds）
///
/// 它不自己建连接，只做"消费者"：从 traffic 服务订所有 key，收到就累加。
/// 三个不同的刷新节奏是这个类最需要注意的地方：
///   33ms   采样折线（30Hz，画图要平滑）
///   500ms  刷"当前速率"小卡片
///   1000ms 刷明细表（表格变化太频繁反而看不清）
class MonitorViewModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList sources READ sources NOTIFY sourcesChanged)          // 所有已注册会话 key
    Q_PROPERTY(QStringList selectedKeys READ selectedKeys NOTIFY selectedKeysChanged)  // 勾选了的
    Q_PROPERTY(QVariantList rows READ rows NOTIFY rowsChanged)                  // 明细表行
    Q_PROPERTY(QVariantList rxRateHistory READ rxRateHistory NOTIFY historyChanged)  // 折线数据
    Q_PROPERTY(QVariantList txRateHistory READ txRateHistory NOTIFY historyChanged)
    Q_PROPERTY(qint64 totalRxBytes READ totalRxBytes NOTIFY rowsChanged)        // 汇总，跟明细一起刷
    Q_PROPERTY(qint64 totalTxBytes READ totalTxBytes NOTIFY rowsChanged)
    Q_PROPERTY(int totalRxPackets READ totalRxPackets NOTIFY rowsChanged)
    Q_PROPERTY(int totalTxPackets READ totalTxPackets NOTIFY rowsChanged)
    Q_PROPERTY(double currentRxRate READ currentRxRate NOTIFY rateChanged)      // 当前速率，单独信号
    Q_PROPERTY(double currentTxRate READ currentTxRate NOTIFY rateChanged)
    // rateChanged 和 historyChanged 分开：前者 500ms 一次，后者 33ms 一次，
    // 合成一个信号的话速率卡片会被迫跟着 30Hz 刷新，白烧 CPU
    Q_PROPERTY(int windowSeconds READ windowSeconds CONSTANT)                  // 给标题用："最近 N 秒速率"
    Q_PROPERTY(int sampleIntervalMs READ sampleIntervalMs CONSTANT)
public:
    explicit MonitorViewModel(jjcom::services::GlobalTrafficService *traffic,
                              QObject *parent = nullptr);

    QStringList sources() const { return m_sources; }
    QStringList selectedKeys() const { return m_selectedKeys; }
    QVariantList rows() const { return m_rows; }
    QVariantList rxRateHistory() const { return m_rxHistory; }
    QVariantList txRateHistory() const { return m_txHistory; }

    qint64 totalRxBytes() const { return m_totalRx; }
    qint64 totalTxBytes() const { return m_totalTx; }
    int    totalRxPackets() const { return m_totalRxPackets; }
    int    totalTxPackets() const { return m_totalTxPackets; }
    double currentRxRate() const { return m_currentRxRate; }
    double currentTxRate() const { return m_currentTxRate; }
    int    windowSeconds() const { return kWindowSeconds; }
    int    sampleIntervalMs() const { return kTimerMs; }

    Q_INVOKABLE void setKeySelected(const QString &key, bool selected);   // 勾选框回调
    Q_INVOKABLE void clearStats();                                        // 清空统计但保留勾选状态

signals:
    void sourcesChanged();
    void selectedKeysChanged();
    void rowsChanged();
    void historyChanged();
    void rateChanged();

private slots:
    void refreshSources();                 // 重新拉可监控 key 列表（会话增删时触发）
    void onTrafficBytes(const QString &driverKey, qint64 channelId, qint64 ringOffset,
                        qint64 bytes, qint64 timestampMs);
    // 收数据：只累加计数，**不在这里刷新 UI** —— 刷新交给 tick()，
    // 否则 100Hz 的数据流会让界面每 10ms 重排一次
    void onTrafficBytesSent(const QString &driverKey, qint64 channelId, qint64 bytes);
    void onTrafficState(const QString &driverKey, int state, const QString &detail);
    // 状态变化立即 rebuildRows()（不等 1 秒定时器），否则插拔线要等一屏才反应
    void tick();
    // 33ms 心跳：采样折线、按累积时间分别触发 rows(1s) 和 chip(0.5s) 刷新

private:
    struct KeyStats {
        qint64 rxBytes = 0;      // 该会话累计收到的字节
        qint64 txBytes = 0;
        int    rxPackets = 0;    // 收到几次（按"一次 fed 数据"算一包）
        int    txPackets = 0;
        int    state = 0;        // -1 未知 / 0 未连接 / 1 连接中 / 2 已连接
        QString detail;
    };

    bool    isSelected(const QString &key) const;
    void    rebuildRows();            // 把 m_stats 转成 QML 能吃的 QVariantList
    QString stateText(int state) const;

    /// 折线采样：30 秒窗口，30Hz 刷新（定时器 33ms），约 900 点
    static constexpr int kWindowSeconds = 30;
    static constexpr int kSampleHz = 30;
    static constexpr int kTimerMs = 33;                                     // 1000/30 ≈ 33.3
    static constexpr int kWindow = kWindowSeconds * 1000 / kTimerMs;        // ≈ 30 秒的点数（909）
    static constexpr qint64 kRowsRefreshMs = 1000;                          // 明细表仍 1 秒刷新
    static constexpr qint64 kChipRefreshMs = 500;                           // "当前速率" 0.5 秒刷新
    /// 速率用最近 300ms 的滑动窗口平均，避免 33ms 采样把驱动的 20ms 分包放大成锯齿
    /// （一个 20ms 分包可能落在同一个采样点里，直接按点数算会让曲线出现竖直尖峰）
    static constexpr qint64 kRateWindowMs = 300;

    jjcom::services::GlobalTrafficService *m_traffic = nullptr;
    QTimer *m_timer = nullptr;   // 33ms 心跳，父对象设为 this

    QStringList  m_sources;        // 所有 key
    QStringList  m_selectedKeys;   // 勾选的 key（界面绑这个）
    /// 用户手动取消勾选的 key；新出现的会话默认勾选，但不覆盖用户的取消操作
    QSet<QString> m_userDisabled;  // 只记"用户主动取消过"的，新 key 不在里面就默认勾选
    QHash<QString, KeyStats> m_stats;

    // 当前 1 秒窗口内的增量
    qint64 m_windowRx = 0;   // 这个 tick 区间收到的字节，用来算瞬时速率
    qint64 m_windowTx = 0;

    QVariantList m_rows;       // 明细快照（1 秒重建一次）
    QVariantList m_rxHistory;  // 折线点，定长 = kWindow，满了从头覆盖
    QVariantList m_txHistory;

    qint64 m_totalRx = 0;
    qint64 m_totalTx = 0;
    int    m_totalRxPackets = 0;
    int    m_totalTxPackets = 0;
    double m_currentRxRate = 0.0;
    double m_currentTxRate = 0.0;
    QElapsedTimer m_rateClock;   // 单调时钟：算速率不能用系统时间，会被校时影响
    qint64 m_nowMs = 0;          // 自启动以来的毫秒数
    qint64 m_rowsAccumMs = 0;    // 累积器：加起来 >= kRowsRefreshMs 才重建明细
    qint64 m_chipAccumMs = 0;
    QList<QPair<qint64, qint64>> m_rxSamples;   // (累计毫秒, 该 tick 的字节数) —— 300ms 滑窗用
    QList<QPair<qint64, qint64>> m_txSamples;
};

} // namespace jjcom::modules::monitor

#endif
