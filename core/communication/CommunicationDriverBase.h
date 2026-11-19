#ifndef JJCOM_CORE_COMMUNICATIONDRIVERBASE_H
#define JJCOM_CORE_COMMUNICATIONDRIVERBASE_H

#include "core/interfaces/ICommunicationDriver.h"

namespace jjcom::core {

/// 所有驱动的公共基类。子类只实现 doOpen/doClose/doWrite。
/// 统一状态机、错误上报、日志埋点。
class CommunicationDriverBase : public ICommunicationDriver {
    Q_OBJECT
public:
    explicit CommunicationDriverBase(QObject *parent = nullptr);

    bool open() final;
    void close() final;
    qint64 sendData(qint64 channelId, const QByteArray &payload) final;

    bool isConnected() const final { return m_state == ConnectionState::Connected; }
    ConnectionState state() const final { return m_state; }

protected:
    virtual bool doOpen(QString *error) = 0;
    virtual void doClose() = 0;
    virtual qint64 doWrite(qint64 channelId, const QByteArray &payload) = 0;

    void emitDataReceived(qint64 channelId, const QByteArray &chunk, qint64 timestampMs);
    void setState(ConnectionState s, const QString &detail = QString());
    void reportError(int code, const QString &message, const QString &detail = QString());

    ConnectionState m_state = ConnectionState::Disconnected;
    CommunicationConfig m_config;
};

} // namespace jjcom::core

#endif
