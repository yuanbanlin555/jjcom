#ifndef JJCOM_CORE_COMMUNICATIONDRIVERBASE_H
#define JJCOM_CORE_COMMUNICATIONDRIVERBASE_H

#include "core/interfaces/ICommunicationDriver.h"

namespace jjcom::core {

/// 所有驱动的公共基类。子类只实现 doOpen/doClose/doWrite。
/// 统一状态机、错误上报、日志埋点 —— 这些每个驱动都要做的事放基类，避免四份重复代码。
///
/// 模板方法模式：open()/close()/sendData() 在基类里 final 掉，
/// 负责"发信号前先改状态"这类固定套路；子类只管真正的 I/O。
class CommunicationDriverBase : public ICommunicationDriver {
    Q_OBJECT
public:
    explicit CommunicationDriverBase(QObject *parent = nullptr);

    bool open() final;      // final：禁止子类覆盖，保证状态机不会被绕过
    void close() final;
    qint64 sendData(qint64 channelId, const QByteArray &payload) final;

    bool isConnected() const final { return m_state == ConnectionState::Connected; }
    ConnectionState state() const final { return m_state; }

protected:
    // 三个纯虚函数就是子类要干的全部事情；失败时往 error 里写原因
    virtual bool doOpen(QString *error) = 0;
    virtual void doClose() = 0;
    virtual qint64 doWrite(qint64 channelId, const QByteArray &payload) = 0;

    void emitDataReceived(qint64 channelId, const QByteArray &chunk, qint64 timestampMs);
    // 收数据统一走这里：内部会切到 UI 线程再发 dataReceived，子类不要自己 emit

    void setState(ConnectionState s, const QString &detail = QString());
    // 改状态 + 发 stateChanged 的唯一入口；同值会跳过，避免 UI 抖动

    void reportError(int code, const QString &message, const QString &detail = QString());
    // 填 CommunicationError 并 emit errorOccurred，同时进日志

    ConnectionState m_state = ConnectionState::Disconnected;
    CommunicationConfig m_config;
};

} // namespace jjcom::core

#endif
