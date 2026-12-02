#ifndef JJCOM_SERVICES_GLOBALTRAFFICSERVICE_H
#define JJCOM_SERVICES_GLOBALTRAFFICSERVICE_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QHash>
#include <QPointer>
#include <QByteArray>

#include "core/interfaces/ICommunicationDriver.h"

namespace jjcom::services {

/// 跨模块业务数据总线。按 driverKey 真实路由，订阅者不会收到无关数据。
/// 所有 publish 由 Controller 在 RingBuffer.append 成功后调用。
///
/// 和 EventBus 的分工：EventBus 只传"有件事发生了"（QVariantMap，弱类型）；
/// 这里是强类型接口（偏移、字节数、状态枚举都是具体类型），
/// 代价是"加一种新事件类型要改这个头文件"。
///
/// driverKey 形如 "serial#0" / "attitude#0"：模块名#序号，是还原数据的唯一标识。
class GlobalTrafficService : public QObject {
    Q_OBJECT
public:
    // 四类事件。订阅时要指定类型，避免收到不需要的数据（监控页只要 BytesAppended/StateChanged）
    enum class SignalType {
        BytesAppended,    // 有新字节写入 RingBuffer
        StateChanged,     // 连接状态变化
        ErrorOccurred,    // 出错
        BytesSent         // 确认写出
    };

    explicit GlobalTrafficService(QObject *parent = nullptr);

    void registerDriverKey(const QString &driverKey);      // 会话创建时登记，监控页据此列出可监控对象
    void unregisterDriverKey(const QString &driverKey);    // 会话销毁时注销（会顺带清 lastState 缓存）
    QStringList registeredDriverKeys() const;

    /// 最近一次状态（key 不存在时返回 {-1, 空}）。
    /// 监控页晚于连接创建时，用它补回缺失的初始状态 —— 否则后打开的监控页只能看到"未知"。
    QPair<int, QString> lastState(const QString &driverKey) const;

    /// 订阅指定 driverKey 的指定信号类型。返回 token。
    // method 的签名要与接收的实参匹配，如 "onBytes(QString,qint64,qint64,qint64,qint64)"
    int  subscribe(const QString &driverKey, SignalType type,
                   QObject *receiver, const char *method);
    void unsubscribe(int token);

    // ---- Controller 调用入口 ----
    void publishBytes(const QString &driverKey, qint64 channelId,
                      qint64 ringOffset, qint64 bytes, qint64 timestampMs);
    void publishState(const QString &driverKey, jjcom::core::ConnectionState state,
                      const QString &detail = QString());
    void publishError(const QString &driverKey, const jjcom::core::CommunicationError &error);
    void publishBytesSent(const QString &driverKey, qint64 channelId, qint64 bytes);

signals:
    /// 可用 driverKey 列表变化（模块创建/销毁会话时触发）
    void driverKeysChanged();

    /// 服务级广播：带 driverKey，供监控页等跨模块消费者直接连接，无需逐一订阅。
    /// 区别：订阅是按 key 精准投递；这些信号是"全网广播"，连接方自己按 key 过滤。
    void trafficBytes(const QString &driverKey, qint64 channelId, qint64 ringOffset,
                      qint64 bytes, qint64 timestampMs);
    void trafficState(const QString &driverKey, int state, const QString &detail);
                      // state 这里用 int 而不是枚举：跨信号传递时省掉一次元类型转换
    void trafficBytesSent(const QString &driverKey, qint64 channelId, qint64 bytes);
    void trafficError(const QString &driverKey, const jjcom::core::CommunicationError &error);

private:
    struct Subscription {
        int token = 0;
        QPointer<QObject> receiver;   // 接收者被销毁后自动变空，投递时跳过
        QByteArray method;            // 已规范化的方法签名
        SignalType type = SignalType::BytesAppended;
    };

    QHash<QString, QList<Subscription>> m_subs;  // driverKey -> subs
    QHash<QString, QPair<int, QString>> m_lastStates; // driverKey -> (state, detail) 状态快照缓存
    int m_nextToken = 1;
};

} // namespace jjcom::services

#endif
