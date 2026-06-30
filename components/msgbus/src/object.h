#ifndef MSGBUS_OBJECT_H
#define MSGBUS_OBJECT_H

#include <QHash>
#include <QObject>
#include <QString>
#include <QVariant>
#include <functional>

#include "msgbus_global.h"
#include "message.h"
#include "threads.h"

namespace Tool {

class Bus;

/// notify 处理签名：一对多广播，无返回值。
using NotifyHandler = std::function<void(const QVariant&)>;
/// invoke 处理签名：一对一请求-响应，带返回值。
using InvokeHandler = std::function<QVariant(const QVariant&)>;

/**
 * @brief 模块基类。继承后获得 订阅 / 发布 / 同步调用 能力。
 *
 * 继承 QObject 以支持线程亲和性与跨线程投递。子类重写 name() 返回可读名字，
 * 重写 init()（用 MSG_INIT 宏）在其中用 MSG_BIND / bindInvoke 声明订阅。
 *
 * 生命周期：构造时自动注册到 Bus 并按 ObjType 移动到对应线程；
 * 析构时自动注销所有订阅，不会留下野指针。init() 由 Bus::startup() 触发。
 *
 * 线程模型（梯度2）：
 *   - publish：同线程直接调用（同步），跨线程投递到订阅者线程（异步）。
 *   - invoke：同线程直接调用，跨线程投递 + QEventLoop 阻塞等待响应/超时。
 *
 * 注意：Object 跨线程时，其析构必须发生在 thread() 所在线程（Qt 亲和性约束）。
 *       worker 线程对象建议堆分配并在该线程 deleteLater，勿在主线程直接 delete。
 */
class MSGBUS_EXPORT Object : public QObject
{
    Q_OBJECT
public:
    explicit Object(ObjType type = ObjType::Gui, QObject* parent = nullptr);
    ~Object() override;

    Object(const Object&) = delete;
    Object& operator=(const Object&) = delete;

    /// 订阅 notify（一对多）。由 MSG_BIND 宏调用。
    void bind(const QString& topic, NotifyHandler h);
    /// 注册 invoke 处理者（一对一）。同一 topic 重复注册将被拒绝并告警。
    void bindInvoke(const QString& topic, InvokeHandler h);

    /// 注册 invoke 处理者（成员方法版）。handler 返回 QVariant。
    template <class C>
    void bindInvoke(const QString& topic, QVariant (C::*method)(const QVariant&)) {
        bindInvoke(topic, [this, method](const QVariant& v) {
            return (static_cast<C*>(this)->*method)(v);
        });
    }

    /// 发布：一对多广播。同线程同步直调，跨线程异步投递。
    void publish(const QString& topic, const QVariant& payload = {});

    /// 同步调用：一对一请求-响应。同线程直调；跨线程阻塞到 timeout。
    Response invoke(const QString& topic, const QVariant& payload, int timeoutMs);

    /// 可读名字，用于 Message.from 与日志。子类必须实现。
    virtual QString name() const = 0;

protected:
    /// 子类重写：在此用 MSG_BIND / bindInvoke 声明订阅。由 Bus::startup() 触发。
    /// 在 startup 调用线程执行，应只做订阅注册，不访问线程相关数据。
    virtual void init() {}

private:
    friend class Bus;
    void dispatchNotify(const Message& msg);
    QVariant dispatchInvoke(const Message& msg);

    // 梯度1：Dispatcher 内联为两张 handler 表。
    QHash<QString, NotifyHandler> m_notifyHandlers;
    QHash<QString, InvokeHandler> m_invokeHandlers;
};

/// 子类用此宏重写 init()。
#define MSG_INIT void init() override
/// 订阅 notify：MSG_BIND("topic", onMethod) —— onMethod 签名 void(const QVariant&)。
#define MSG_BIND(topic, method) \
    bind(topic, [this](const QVariant& v) { this->method(v); })
/// 注册 invoke 处理者：MSG_BIND_INVOKE("topic", handler)
///   handler 可为返回 QVariant 的成员方法，或 [this](const QVariant&)->QVariant 的 lambda。
#define MSG_BIND_INVOKE(topic, handler) bindInvoke(topic, handler)

} // namespace Tool

#endif // MSGBUS_OBJECT_H
