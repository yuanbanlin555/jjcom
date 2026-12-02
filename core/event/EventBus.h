#ifndef JJCOM_CORE_EVENTBUS_H
#define JJCOM_CORE_EVENTBUS_H

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QMultiHash>
#include <QPointer>

namespace jjcom::core {

/// 全局事件总线。收窄为"通知性质"事件专用，不承载业务数据。
/// 业务数据通过 GlobalTrafficService 强类型路由（强类型的好处是编译期能查，坏处是加一种数据要改接口）。
/// 用法：subscribe("xxx", this, "onXxx") 拿一个 token，销毁前 unsubscribe(token)。
class EventBus : public QObject {
    Q_OBJECT
public:
    explicit EventBus(QObject *parent = nullptr);

    int  subscribe(const QString &topic, QObject *receiver, const char *method);   // 返回销号 token
    void unsubscribe(int token);                                                   // 按 token 精确退订

    void publish(const QString &topic, const QVariantMap &payload = {});           // payload 可选

private:
    struct Subscription {
        int token;                    // 退订凭证，全局自增
        QPointer<QObject> receiver;   // QPointer：对象被 delete 后自动变 null，publish 时能跳过
        QByteArray method;            // 已规范化成 "onXxx(QVariantMap)" 的签名
    };

    QMultiHash<QString, Subscription> m_subs;   // 一个 topic 允许多个订阅者
    int m_nextToken = 1;
};

} // namespace jjcom::core

#endif
