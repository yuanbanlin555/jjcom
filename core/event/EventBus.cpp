#include "core/event/EventBus.h"

#include <QMetaMethod>
#include <QMetaObject>

namespace jjcom::core {

EventBus::EventBus(QObject *parent)
    : QObject(parent)
{
}

int EventBus::subscribe(const QString &topic, QObject *receiver, const char *method)
{
    Subscription sub;
    sub.token = m_nextToken++;                                        // 分配一个唯一退订凭证
    sub.receiver = receiver;
    sub.method = QMetaObject::normalizedSignature(method);
    // normalizedSignature 把 "onData(QVariantMap)" 这类写法统一（去空格、去 const 引用差异），
    // 不规范化的话，手写签名的空格不一致就会 invokeMethod 失败且没有任何提示
    m_subs.insert(topic, sub);                                        // QMultiHash：同 topic 可挂多个
    return sub.token;
}

void EventBus::unsubscribe(int token)
{
    for (auto it = m_subs.begin(); it != m_subs.end(); ++it) {
        if (it.value().token == token) {
            it = m_subs.erase(it);   // erase 返回下一个迭代器；直接 erase(it) 后 it 就悬空了
            return;
        }
    }
}

void EventBus::publish(const QString &topic, const QVariantMap &payload)
{
    const auto subs = m_subs.values(topic);   // 先拷一份：投递过程中若有订阅者当场退订，遍历才不会失效
    for (const Subscription &sub : subs) {
        if (!sub.receiver)                    // QPointer 为空 = 对象已销毁，跳过
            continue;
        QMetaObject::invokeMethod(sub.receiver.data(), sub.method.constData(),
                                  Qt::QueuedConnection,     // 排队投递：publish 立即返回，回调在事件循环里执行
                                  Q_ARG(QVariantMap, payload));
    }
}

} // namespace jjcom::core
