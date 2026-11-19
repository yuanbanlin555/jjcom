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

    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &MonitorViewModel::tick);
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

    // 首次进入或旧选择失效时，默认全选
    QStringList validSelection;
    for (const QString &key : std::as_const(m_selectedKeys)) {
        if (m_sources.contains(key))
            validSelection.append(key);
    }
    if (validSelection.isEmpty())
        validSelection = m_sources;
    if (validSelection != m_selectedKeys) {
        m_selectedKeys = validSelection;
        emit selectedKeysChanged();
    }

    emit sourcesChanged();
    rebuildRows();
}

void MonitorViewModel::setKeySelected(const QString &key, bool selected)
{
    if (selected && !m_selectedKeys.contains(key))
        m_selectedKeys.append(key);
    else if (!selected)
        m_selectedKeys.removeAll(key);
    else
        return;

    emit selectedKeysChanged();
    rebuildRows();
}

void MonitorViewModel::clearStats()
{
    m_stats.clear();
    m_windowRx = 0;
    m_windowTx = 0;
    m_currentRxRate = 0.0;
    m_currentTxRate = 0.0;
    m_rxHistory.fill(0.0);
    m_txHistory.fill(0.0);
    emit historyChanged();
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
}

void MonitorViewModel::tick()
{
    m_currentRxRate = static_cast<double>(m_windowRx);
    m_currentTxRate = static_cast<double>(m_windowTx);
    m_windowRx = 0;
    m_windowTx = 0;

    m_rxHistory.append(m_currentRxRate);
    m_txHistory.append(m_currentTxRate);
    while (m_rxHistory.size() > kWindow)
        m_rxHistory.removeFirst();
    while (m_txHistory.size() > kWindow)
        m_txHistory.removeFirst();

    emit historyChanged();
    rebuildRows();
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
