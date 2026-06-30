#include "object.h"
#include "bus.h"

namespace Tool {

Object::Object(ObjType type, QObject* parent)
    : QObject(parent)
{
    Bus::instance()->registe(this);
    if (type == ObjType::Worker) {
        moveToThread(Threads::instance()->workerThread());
    }
}

Object::~Object()
{
    // 跨线程对象析构应在 thread() 线程；此处仅注销订阅表条目。
    Bus::instance()->unsubscribe(this);
}

void Object::bind(const QString& topic, NotifyHandler h)
{
    m_notifyHandlers[topic] = std::move(h);
    Bus::instance()->subscribeNotify(this, topic);
}

void Object::bindInvoke(const QString& topic, InvokeHandler h)
{
    // 先到 Bus 登记（重复注册会被拒绝并告警），再本地存 handler。
    Bus::instance()->subscribeInvoke(this, topic);
    m_invokeHandlers[topic] = std::move(h);
}

void Object::publish(const QString& topic, const QVariant& payload)
{
    Bus::instance()->publish(this, topic, payload);
}

Response Object::invoke(const QString& topic, const QVariant& payload, int timeoutMs)
{
    return Bus::instance()->invoke(this, topic, payload, timeoutMs);
}

void Object::dispatchNotify(const Message& msg)
{
    auto it = m_notifyHandlers.constFind(msg.topic);
    if (it != m_notifyHandlers.constEnd()) {
        it.value()(msg.payload);
    }
}

QVariant Object::dispatchInvoke(const Message& msg)
{
    auto it = m_invokeHandlers.constFind(msg.topic);
    if (it != m_invokeHandlers.constEnd()) {
        return it.value()(msg.payload);
    }
    return {};
}

} // namespace Tool
