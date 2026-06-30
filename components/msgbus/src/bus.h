#ifndef MSGBUS_BUS_H
#define MSGBUS_BUS_H

#include <QHash>
#include <QList>
#include <QReadWriteLock>
#include <QString>
#include <QVariant>

#include "msgbus_global.h"
#include "message.h"

namespace Tool {

class Object;

/**
 * @brief 消息总线单例。承担注册 / 路由 / 分发编排（内联 Router 职责）。
 *
 * 典型流程：
 *   1. 各模块构造（自动 registe，按 ObjType 移动到对应线程）
 *   2. Bus::instance()->startup() 触发各模块 init()（即 MSG_INIT 块）完成订阅
 *   3. 模块间 publish / invoke 通信
 *
 * 线程安全（梯度3）：路由表按 topic 哈希分 kBucketCount 个桶，每桶独立 QReadWriteLock。
 *   不同 topic 落不同桶时，其 publish/invoke 可真正并行，避免整表一把锁的竞争。
 *   同 topic 总是落同一桶（哈希固定），订阅/调用仍正确串行化。
 * startup() 可重复调用、幂等（订阅去重）。
 */
class MSGBUS_EXPORT Bus
{
public:
    static Bus* instance();

    /// 注册模块。Object 构造时自动调用。
    void registe(Object* obj);

    /// 启动：触发所有已注册 Object 的 init()。
    void startup();

private:
    friend class Object;
    void subscribeNotify(Object* obj, const QString& topic);
    void subscribeInvoke(Object* obj, const QString& topic);
    void unsubscribe(Object* obj);
    void publish(Object* sender, const QString& topic, const QVariant& payload);
    Response invoke(Object* sender, const QString& topic,
                    const QVariant& payload, int timeoutMs);

    Bus();
    Bus(const Bus&) = delete;
    Bus& operator=(const Bus&) = delete;

    /// 路由桶：notify 订阅者列表 + invoke 处理者，各带独立读写锁。
    struct Bucket {
        QReadWriteLock lock;
        QHash<QString, QList<Object*>> notifySubs;   // topic -> 订阅者列表
        QHash<QString, Object*> invokeHandlers;      // topic -> 处理者
    };
    static constexpr int kBucketCount = 16;
    Bucket m_buckets[kBucketCount];
    Bucket& bucketFor(const QString& topic);

    QReadWriteLock m_registeredLock;
    QList<Object*> m_registered;
};

} // namespace Tool

#endif // MSGBUS_BUS_H
