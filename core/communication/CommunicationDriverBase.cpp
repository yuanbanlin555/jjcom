#include "core/communication/CommunicationDriverBase.h"
#include "core/logger/Logger.h"
#include "core/error_codes.h"

#include <QDateTime>

namespace jjcom::core {

CommunicationDriverBase::CommunicationDriverBase(QObject *parent)
    : ICommunicationDriver(parent)
{
}

bool CommunicationDriverBase::open()
{
    if (m_state != ConnectionState::Disconnected && m_state != ConnectionState::Error) {
        reportError(static_cast<int>(ErrorCode::DriverOpenFailed),
                    QStringLiteral("当前状态不允许打开连接"),
                    QStringLiteral("state=%1").arg(static_cast<int>(m_state)));
        return false;
    }

    setState(ConnectionState::Connecting);
    QString error;
    if (!doOpen(&error)) {
        reportError(static_cast<int>(ErrorCode::DriverOpenFailed),
                    QStringLiteral("连接打开失败"),
                    error);
        setState(ConnectionState::Error);
        return false;
    }
    return true;
}

void CommunicationDriverBase::close()
{
    if (m_state == ConnectionState::Disconnected)
        return;
    setState(ConnectionState::Disconnecting);
    doClose();
    setState(ConnectionState::Disconnected);
}

qint64 CommunicationDriverBase::sendData(qint64 channelId, const QByteArray &payload)
{
    if (m_state != ConnectionState::Connected) {
        reportError(static_cast<int>(ErrorCode::DriverNotConnected),
                    QStringLiteral("未连接，无法发送数据"),
                    QString());
        return -1;
    }
    if (payload.isEmpty())
        return 0;

    const qint64 written = doWrite(channelId, payload);
    if (written < 0) {
        reportError(static_cast<int>(ErrorCode::DriverWriteFailed),
                    QStringLiteral("数据发送失败"),
                    QStringLiteral("channel=%1, size=%2").arg(channelId).arg(payload.size()));
        return -1;
    }
    emit bytesWritten(channelId, written);
    return written;
}

void CommunicationDriverBase::emitDataReceived(qint64 channelId, const QByteArray &chunk, qint64 timestampMs)
{
    emit dataReceived(channelId, chunk, timestampMs);
}

void CommunicationDriverBase::setState(ConnectionState s, const QString &detail)
{
    if (m_state == s)
        return;
    m_state = s;
    emit stateChanged(s, detail);
}

void CommunicationDriverBase::reportError(int code, const QString &message, const QString &detail)
{
    CommunicationError err;
    err.code = code;
    err.message = message;
    err.detail = detail;
    err.source = driverType();
    emit errorOccurred(err);
    Logger::instance().warning(QStringLiteral("driver"), message + QStringLiteral(" (") + detail + QStringLiteral(")"));
}

} // namespace jjcom::core
