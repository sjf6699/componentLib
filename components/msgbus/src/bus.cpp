#include "bus.h"
#include "object.h"

#include <QDebug>
#include <QEventLoop>
#include <QPointer>
#include <QSharedPointer>
#include <QThread>
#include <QTimer>
#include <memory>

namespace Tool {

Bus* Bus::instance()
{
    static Bus inst;
    return &inst;
}

Bus::Bus() = default;

Bus::Bucket& Bus::bucketFor(const QString& topic)
{
    return m_buckets[qHash(topic) % kBucketCount];
}

void Bus::registe(Object* obj)
{
    QWriteLocker l(&m_registeredLock);
    if (!m_registered.contains(obj)) {
        m_registered.append(obj);
    }
}

void Bus::startup()
{
    // 拷贝一份再触发 init()，避免 init() 内连锁修改 m_registered。
    QList<Object*> registered;
    {
        QReadLocker l(&m_registeredLock);
        registered = m_registered;
    }
    for (Object* obj : registered) {
        obj->init();
    }
}

void Bus::subscribeNotify(Object* obj, const QString& topic)
{
    Bucket& b = bucketFor(topic);
    QWriteLocker l(&b.lock);
    auto& list = b.notifySubs[topic];
    if (!list.contains(obj)) {
        list.append(obj);
    }
}

void Bus::subscribeInvoke(Object* obj, const QString& topic)
{
    Bucket& b = bucketFor(topic);
    QWriteLocker l(&b.lock);
    if (b.invokeHandlers.contains(topic)) {
        qWarning("MsgBus: duplicate invoke handler for topic '%s' "
                 "(existing: '%s', new: '%s'). invoke is one-to-one; "
                 "registration refused.",
                 qPrintable(topic),
                 qPrintable(b.invokeHandlers.value(topic)->name()),
                 qPrintable(obj->name()));
        Q_ASSERT_X(false, "Bus::subscribeInvoke", "duplicate invoke handler");
        return;
    }
    b.invokeHandlers[topic] = obj;
}

void Bus::unsubscribe(Object* obj)
{
    // 对象可能订阅了任意桶的任意 topic，需遍历所有桶清理。
    for (int i = 0; i < kBucketCount; ++i) {
        Bucket& b = m_buckets[i];
        QWriteLocker l(&b.lock);
        for (auto it = b.notifySubs.begin(); it != b.notifySubs.end();) {
            it.value().removeAll(obj);
            if (it.value().isEmpty()) {
                it = b.notifySubs.erase(it);
            } else {
                ++it;
            }
        }
        for (auto it = b.invokeHandlers.begin(); it != b.invokeHandlers.end();) {
            if (it.value() == obj) {
                it = b.invokeHandlers.erase(it);
            } else {
                ++it;
            }
        }
    }
    QWriteLocker l(&m_registeredLock);
    m_registered.removeAll(obj);
}

void Bus::publish(Object* sender, const QString& topic, const QVariant& payload)
{
    // 持读锁拷贝订阅者快照，释放锁后再投递，避免投递期间回调又抢锁死锁。
    QList<Object*> subs;
    {
        Bucket& b = bucketFor(topic);
        QReadLocker l(&b.lock);
        auto it = b.notifySubs.constFind(topic);
        if (it == b.notifySubs.constEnd()) {
            return;
        }
        subs = it.value();
    }
    Message msg{topic, sender ? sender->name() : QString(), payload};
    for (Object* sub : subs) {
        // AutoConnection：同线程直接调用（同步），跨线程投递队列（异步）。
        QPointer<Object> guard(sub);
        QMetaObject::invokeMethod(sub, [guard, msg]() {
            if (guard) {
                guard->dispatchNotify(msg);
            }
        }, Qt::AutoConnection);
    }
}

Response Bus::invoke(Object* sender, const QString& topic,
                     const QVariant& payload, int timeoutMs)
{
    Object* handler = nullptr;
    {
        Bucket& b = bucketFor(topic);
        QReadLocker l(&b.lock);
        auto it = b.invokeHandlers.constFind(topic);
        if (it == b.invokeHandlers.constEnd()) {
            return {InvokeStatus::NoHandler, {}};
        }
        handler = it.value();
    }

    Message msg{topic, sender ? sender->name() : QString(), payload};

    // 同线程：直接调用，避免 QEventLoop 死锁（见 DESIGN 1.4）。
    if (handler->thread() == QThread::currentThread()) {
        return {InvokeStatus::Ok, handler->dispatchInvoke(msg)};
    }

    // 跨线程：投递到 handler 线程，QEventLoop 阻塞等待响应或超时。
    // result 用 shared_ptr 保活：超时返回后 handler 仍可能异步写入，避免悬垂。
    auto result = std::make_shared<std::pair<InvokeStatus, QVariant>>(
        std::make_pair(InvokeStatus::Timeout, QVariant{}));
    auto loop = QSharedPointer<QEventLoop>::create();
    QPointer<QEventLoop> loopGuard(loop.data());

    // 超时退出（初始状态为 Timeout，超时触发即返回该状态）。
    QTimer::singleShot(timeoutMs, loop.data(), [loopGuard]() {
        if (loopGuard) {
            loopGuard->quit();
        }
    });

    // 投递到 handler 线程执行，写回结果并唤醒。
    QPointer<Object> handlerGuard(handler);
    QMetaObject::invokeMethod(handler, [handlerGuard, msg, result, loopGuard]() {
        if (handlerGuard) {
            result->second = handlerGuard->dispatchInvoke(msg);
            result->first = InvokeStatus::Ok;
        }
        if (loopGuard) {
            loopGuard->quit();
        }
    }, Qt::QueuedConnection);

    loop->exec();
    return {result->first, result->second};
}

} // namespace Tool
