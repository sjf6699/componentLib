#ifndef MSGBUS_THREADS_H
#define MSGBUS_THREADS_H

#include <QThread>

#include "msgbus_global.h"

namespace Tool {

/// 线程亲和性类型。Gui 留主线程，Worker 跑独立工作线程（带事件循环）。
enum class ObjType { Gui, Worker };

/**
 * @brief 线程池单例。梯度2 提供 worker 线程，跑 QThread 默认事件循环，
 *        使 moveToThread 到 worker 的 Object 能接收跨线程投递的消息。
 */
class MSGBUS_EXPORT Threads
{
public:
    static Threads* instance();

    QThread* workerThread();

private:
    Threads();
    ~Threads();
    Threads(const Threads&) = delete;
    Threads& operator=(const Threads&) = delete;

    QThread m_worker;
};

} // namespace Tool

#endif // MSGBUS_THREADS_H
