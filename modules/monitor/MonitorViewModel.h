#ifndef JJCOM_MODULES_MONITOR_MONITORVIEWMODEL_H
#define JJCOM_MODULES_MONITOR_MONITORVIEWMODEL_H

#include <QHash>
#include <QList>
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
class MonitorViewModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList sources READ sources NOTIFY sourcesChanged)
    Q_PROPERTY(QStringList selectedKeys READ selectedKeys NOTIFY selectedKeysChanged)
    Q_PROPERTY(QVariantList rows READ rows NOTIFY rowsChanged)
    Q_PROPERTY(QVariantList rxRateHistory READ rxRateHistory NOTIFY historyChanged)
    Q_PROPERTY(QVariantList txRateHistory READ txRateHistory NOTIFY historyChanged)
    Q_PROPERTY(qint64 totalRxBytes READ totalRxBytes NOTIFY rowsChanged)
    Q_PROPERTY(qint64 totalTxBytes READ totalTxBytes NOTIFY rowsChanged)
    Q_PROPERTY(int totalRxPackets READ totalRxPackets NOTIFY rowsChanged)
    Q_PROPERTY(int totalTxPackets READ totalTxPackets NOTIFY rowsChanged)
    Q_PROPERTY(double currentRxRate READ currentRxRate NOTIFY rowsChanged)
    Q_PROPERTY(double currentTxRate READ currentTxRate NOTIFY rowsChanged)
    Q_PROPERTY(int windowSeconds READ windowSeconds CONSTANT)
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
    int    windowSeconds() const { return kWindow; }

    Q_INVOKABLE void setKeySelected(const QString &key, bool selected);
    Q_INVOKABLE void clearStats();

signals:
    void sourcesChanged();
    void selectedKeysChanged();
    void rowsChanged();
    void historyChanged();

private slots:
    void refreshSources();
    void onTrafficBytes(const QString &driverKey, qint64 channelId, qint64 ringOffset,
                        qint64 bytes, qint64 timestampMs);
    void onTrafficBytesSent(const QString &driverKey, qint64 channelId, qint64 bytes);
    void onTrafficState(const QString &driverKey, int state, const QString &detail);
    void tick();

private:
    struct KeyStats {
        qint64 rxBytes = 0;
        qint64 txBytes = 0;
        int    rxPackets = 0;
        int    txPackets = 0;
        int    state = 0;
        QString detail;
    };

    bool    isSelected(const QString &key) const;
    void    rebuildRows();
    QString stateText(int state) const;

    static constexpr int kWindow = 60;

    jjcom::services::GlobalTrafficService *m_traffic = nullptr;
    QTimer *m_timer = nullptr;

    QStringList  m_sources;
    QStringList  m_selectedKeys;
    QHash<QString, KeyStats> m_stats;

    // 当前 1 秒窗口内的增量
    qint64 m_windowRx = 0;
    qint64 m_windowTx = 0;

    QVariantList m_rows;
    QVariantList m_rxHistory;
    QVariantList m_txHistory;

    qint64 m_totalRx = 0;
    qint64 m_totalTx = 0;
    int    m_totalRxPackets = 0;
    int    m_totalTxPackets = 0;
    double m_currentRxRate = 0.0;
    double m_currentTxRate = 0.0;
};

} // namespace jjcom::modules::monitor

#endif
