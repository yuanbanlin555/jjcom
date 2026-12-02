#include "modules/monitor/MonitorViewModel.h"

#include "services/GlobalTrafficService.h"

#include <QTimer>
#include <QVariantMap>

#include <utility>

namespace jjcom::modules::monitor {

MonitorViewModel::MonitorViewModel(jjcom::services::GlobalTrafficService *traffic,
                                   QObject *parent)
    : QObject(parent)
    , m_traffic(traffic)
    , m_timer(new QTimer(this))
{
    m_rxHistory.reserve(kWindow);
    m_txHistory.reserve(kWindow);
    for (int i = 0; i < kWindow; ++i) {
        m_rxHistory.append(0.0);
        m_txHistory.append(0.0);
    }

    if (m_traffic) {
        connect(m_traffic, &jjcom::services::GlobalTrafficService::driverKeysChanged,
                this, &MonitorViewModel::refreshSources);
        connect(m_traffic, &jjcom::services::GlobalTrafficService::trafficBytes,
                this, &MonitorViewModel::onTrafficBytes);
        connect(m_traffic, &jjcom::services::GlobalTrafficService::trafficBytesSent,
                this, &MonitorViewModel::onTrafficBytesSent);
        connect(m_traffic, &jjcom::services::GlobalTrafficService::trafficState,
                this, &MonitorViewModel::onTrafficState);
    }

    m_timer->setInterval(kTimerMs);
    // 22ms 级的间隔必须用精确定时器，否则默认粗定时器会把实际频率压到 40Hz 以下
    m_timer->setTimerType(Qt::PreciseTimer);
    connect(m_timer, &QTimer::timeout, this, &MonitorViewModel::tick);
    m_rateClock.start();
    m_timer->start();

    refreshSources();
}

bool MonitorViewModel::isSelected(const QString &key) const
{
    return m_selectedKeys.contains(key);
}

void MonitorViewModel::refreshSources()
{
    if (!m_traffic)
        return;

    QStringList sources = m_traffic->registeredDriverKeys();
    sources.sort();
    if (sources == m_sources)
        return;

    m_sources = sources;

    // 保留仍然有效的已选 key；新出现的会话自动勾选（除非用户手动取消过），
    // 这样后接入的模块（如姿态仪表）也能立刻出现在明细里并带上状态
    QStringList validSelection;
    for (const QString &key : std::as_const(m_selectedKeys)) {
        if (m_sources.contains(key))
            validSelection.append(key);
    }
    for (const QString &key : std::as_const(m_sources)) {
        if (!validSelection.contains(key) && !m_userDisabled.contains(key))
            validSelection.append(key);
    }
    QSet<QString> liveKeys;
    for (const QString &key : std::as_const(m_sources))
        liveKeys.insert(key);
    m_userDisabled.intersect(liveKeys);
    if (validSelection != m_selectedKeys) {
        m_selectedKeys = validSelection;
        emit selectedKeysChanged();
    }

    emit sourcesChanged();
    rebuildRows();
}

void MonitorViewModel::setKeySelected(const QString &key, bool selected)
{
    if (selected) {
        m_userDisabled.remove(key);
        if (!m_selectedKeys.contains(key))
            m_selectedKeys.append(key);
        else
            return;
    } else {
        m_userDisabled.insert(key);
        if (!m_selectedKeys.removeAll(key))
            return;
    }

    emit selectedKeysChanged();
    rebuildRows();
}

void MonitorViewModel::clearStats()
{
    m_stats.clear();
    m_windowRx = 0;
    m_windowTx = 0;
    m_rxSamples.clear();
    m_txSamples.clear();
    m_nowMs = 0;
    m_chipAccumMs = 0;
    m_currentRxRate = 0.0;
    m_currentTxRate = 0.0;
    m_rxHistory.fill(0.0);
    m_txHistory.fill(0.0);
    emit historyChanged();
    emit rateChanged();
    rebuildRows();
}

void MonitorViewModel::onTrafficBytes(const QString &driverKey, qint64 channelId,
                                      qint64 ringOffset, qint64 bytes, qint64 timestampMs)
{
    Q_UNUSED(channelId);
    Q_UNUSED(ringOffset);
    Q_UNUSED(timestampMs);

    KeyStats &stats = m_stats[driverKey];
    stats.rxBytes += bytes;
    ++stats.rxPackets;
    if (isSelected(driverKey))
        m_windowRx += bytes;
}

void MonitorViewModel::onTrafficBytesSent(const QString &driverKey, qint64 channelId, qint64 bytes)
{
    Q_UNUSED(channelId);

    KeyStats &stats = m_stats[driverKey];
    stats.txBytes += bytes;
    ++stats.txPackets;
    if (isSelected(driverKey))
        m_windowTx += bytes;
}

void MonitorViewModel::onTrafficState(const QString &driverKey, int state, const QString &detail)
{
    KeyStats &stats = m_stats[driverKey];
    stats.state = state;
    stats.detail = detail;

    // 状态变化立刻反映到明细表，不等 1 秒的定时刷新
    if (isSelected(driverKey))
        rebuildRows();
}

void MonitorViewModel::tick()
{
    const qint64 elapsed = qMax<qint64>(1, m_rateClock.restart());
    m_nowMs += elapsed;

    // 30Hz 采样比驱动 20ms 的分包还密，直接取单 tick 增量会出现 0 / 双倍交替的锯齿；
    // 这里按最近 300ms 滑动窗口求平均，曲线才是平滑的"字节/秒"。
    m_rxSamples.append(qMakePair(m_nowMs, m_windowRx));
    m_txSamples.append(qMakePair(m_nowMs, m_windowTx));
    m_windowRx = 0;
    m_windowTx = 0;

    const qint64 cutoff = m_nowMs - kRateWindowMs;
    while (!m_rxSamples.isEmpty() && m_rxSamples.first().first <= cutoff)
        m_rxSamples.removeFirst();
    while (!m_txSamples.isEmpty() && m_txSamples.first().first <= cutoff)
        m_txSamples.removeFirst();

    qint64 rxSum = 0;
    for (const auto &s : std::as_const(m_rxSamples))
        rxSum += s.second;
    qint64 txSum = 0;
    for (const auto &s : std::as_const(m_txSamples))
        txSum += s.second;

    // 刚启动时窗口还没攒满，用真实经过时间做分母，避免头几帧被放大
    const qint64 span = qMin<qint64>(kRateWindowMs, m_nowMs);
    const double rxRate = span > 0 ? static_cast<double>(rxSum) * 1000.0 / span : 0.0;
    const double txRate = span > 0 ? static_cast<double>(txSum) * 1000.0 / span : 0.0;

    m_rxHistory.append(rxRate);
    m_txHistory.append(txRate);
    while (m_rxHistory.size() > kWindow)
        m_rxHistory.removeFirst();
    while (m_txHistory.size() > kWindow)
        m_txHistory.removeFirst();

    emit historyChanged();

    // "当前速率" 每 0.5 秒刷新一次，曲线仍按 30Hz 走，避免数字疯狂跳动
    m_chipAccumMs += elapsed;
    if (m_chipAccumMs >= kChipRefreshMs) {
        m_chipAccumMs = 0;
        m_currentRxRate = rxRate;
        m_currentTxRate = txRate;
        emit rateChanged();
    }

    // 明细表只按 1 秒刷新，避免 30Hz 重建委托造成闪烁
    m_rowsAccumMs += elapsed;
    if (m_rowsAccumMs >= kRowsRefreshMs) {
        m_rowsAccumMs = 0;
        rebuildRows();
    }
}

QString MonitorViewModel::stateText(int state) const
{
    switch (static_cast<jjcom::core::ConnectionState>(state)) {
    case jjcom::core::ConnectionState::Connected:    return QStringLiteral("已连接");
    case jjcom::core::ConnectionState::Connecting:   return QStringLiteral("连接中");
    case jjcom::core::ConnectionState::Disconnecting:return QStringLiteral("断开中");
    case jjcom::core::ConnectionState::Error:        return QStringLiteral("异常");
    case jjcom::core::ConnectionState::Disconnected:
    default:                                          return QStringLiteral("未连接");
    }
}

void MonitorViewModel::rebuildRows()
{
    QVariantList rows;
    m_totalRx = 0;
    m_totalTx = 0;
    m_totalRxPackets = 0;
    m_totalTxPackets = 0;

    for (const QString &key : std::as_const(m_selectedKeys)) {
        // 监控页晚于连接建立时才打开时，从服务端补齐最近一次状态，避免显示成"未连接"
        if (!m_stats.contains(key) && m_traffic) {
            const auto cached = m_traffic->lastState(key);
            if (cached.first >= 0) {
                KeyStats restored;
                restored.state = cached.first;
                restored.detail = cached.second;
                m_stats.insert(key, restored);
            }
        }

        const KeyStats stats = m_stats.value(key);

        QVariantMap row;
        row.insert(QStringLiteral("key"), key);
        row.insert(QStringLiteral("rxBytes"), static_cast<qlonglong>(stats.rxBytes));
        row.insert(QStringLiteral("txBytes"), static_cast<qlonglong>(stats.txBytes));
        row.insert(QStringLiteral("rxPackets"), stats.rxPackets);
        row.insert(QStringLiteral("txPackets"), stats.txPackets);
        row.insert(QStringLiteral("state"), stats.state);
        row.insert(QStringLiteral("stateText"), stateText(stats.state));
        row.insert(QStringLiteral("detail"), stats.detail);
        rows.append(row);

        m_totalRx += stats.rxBytes;
        m_totalTx += stats.txBytes;
        m_totalRxPackets += stats.rxPackets;
        m_totalTxPackets += stats.txPackets;
    }

    m_rows = rows;
    emit rowsChanged();
}

} // namespace jjcom::modules::monitor
