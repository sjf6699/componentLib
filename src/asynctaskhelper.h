#ifndef ASYNCTASKHELPER_H
#define ASYNCTASKHELPER_H

#include <QFutureWatcher>
#include <QThreadPool>
#include <QPointer>
#include <QCoreApplication>
#include <QtConcurrent/QtConcurrentRun>
#include <QEventLoop>
#include <QTimer>
#include <functional>
#include <memory>

#include "loading_global.h"

namespace ais {
namespace loading {

/**
 * @brief 全局异步任务线程池（最多 5 线程）。
 */
LOADING_KIT_EXPORT QThreadPool *asyncTaskThreadPool();

/**
 * @brief 耗时统计 RAII 工具。
 */
class LOADING_KIT_EXPORT TimeGuard
{
public:
    explicit TimeGuard(const char *name);
    ~TimeGuard();
    TimeGuard(const TimeGuard &) = delete;
    TimeGuard &operator=(const TimeGuard &) = delete;

private:
    const char *m_name;
    std::chrono::high_resolution_clock::time_point m_start;
};

/**
 * @brief 异步任务执行器模板。封装 QtConcurrent::run + QFutureWatcher。
 *
 * 三种用法：
 *   run(task, onFinished)           —— 纯异步，不阻塞，完成回调（范式二）
 *   runWithEventLoop(task, timeout) —— 主线程开嵌套事件循环等，UI 不冻，要返回值（范式一）
 *   runAndWait(task)                —— 硬阻塞，仅非 GUI 线程用
 */
template <typename ResultType = void>
class AsyncTaskRunner
{
public:
    using TaskFunc = std::function<ResultType()>;
    using CallbackFunc = std::function<void(const ResultType &)>;

    /// 纯异步：丢线程池，立即返回，完成时回调。
    static std::shared_ptr<QFutureWatcher<ResultType>> run(TaskFunc task,
                                                           CallbackFunc onFinished = nullptr)
    {
        auto watcher = std::make_shared<QFutureWatcher<ResultType>>();
        if (onFinished) {
            QObject::connect(watcher.get(), &QFutureWatcher<ResultType>::finished,
                             [watcher, onFinished]() {
                                 try {
                                     onFinished(watcher->result());
                                 } catch (const std::exception &e) {
                                     qWarning("AsyncTaskRunner callback error: %s", e.what());
                                 }
                             });
        }
        watcher->setFuture(QtConcurrent::run(asyncTaskThreadPool(), task));
        return watcher;
    }

    /**
     * @brief 主线程开嵌套事件循环等待，UI 保持响应。
     * @note  不可在 QML 上下文调用；超时抛 std::runtime_error。
     *        非主线程调用则同步执行 task。
     */
    static ResultType runWithEventLoop(TaskFunc task, int timeout = -1)
    {
        TimeGuard guard("AsyncTaskRunner::runWithEventLoop");
        if (QThread::currentThread() != QCoreApplication::instance()->thread()) {
            return task();
        }
        auto watcher = std::make_shared<QFutureWatcher<ResultType>>();
        QEventLoop loop;
        QObject::connect(watcher.get(), &QFutureWatcher<ResultType>::finished, &loop, &QEventLoop::quit);
        watcher->setFuture(QtConcurrent::run(asyncTaskThreadPool(), task));
        if (timeout > 0) {
            QTimer::singleShot(timeout, &loop, &QEventLoop::quit);
        }
        loop.exec();
        if (!watcher->isFinished() && timeout > 0) {
            watcher->future().cancel();
            throw std::runtime_error("AsyncTaskRunner task timeout");
        }
        return watcher->result();
    }

    /// 硬阻塞等待，冻结当前线程。仅推荐非 GUI 线程使用。
    static ResultType runAndWait(TaskFunc task)
    {
        QFuture<ResultType> future = QtConcurrent::run(asyncTaskThreadPool(), task);
        future.waitForFinished();
        return future.result();
    }
};

/**
 * @brief void 特化版本。
 */
template <>
class AsyncTaskRunner<void>
{
public:
    using TaskFunc = std::function<void()>;
    using CallbackFunc = std::function<void()>;

    static std::shared_ptr<QFutureWatcher<void>> run(TaskFunc task, CallbackFunc onFinished = nullptr)
    {
        auto watcher = std::make_shared<QFutureWatcher<void>>();
        if (onFinished) {
            QObject::connect(watcher.get(), &QFutureWatcher<void>::finished,
                             [watcher, onFinished]() {
                                 try {
                                     onFinished();
                                 } catch (const std::exception &e) {
                                     qWarning("AsyncTaskRunner callback error: %s", e.what());
                                 }
                             });
        }
        watcher->setFuture(QtConcurrent::run(asyncTaskThreadPool(), task));
        return watcher;
    }

    static void runWithEventLoop(TaskFunc task, int timeout = -1)
    {
        TimeGuard guard("AsyncTaskRunner::runWithEventLoop");
        if (QThread::currentThread() != QCoreApplication::instance()->thread()) {
            task();
            return;
        }
        auto watcher = std::make_shared<QFutureWatcher<void>>();
        QEventLoop loop;
        QObject::connect(watcher.get(), &QFutureWatcher<void>::finished, &loop, &QEventLoop::quit);
        watcher->setFuture(QtConcurrent::run(asyncTaskThreadPool(), task));
        if (timeout > 0) {
            QTimer::singleShot(timeout, &loop, &QEventLoop::quit);
        }
        loop.exec();
        if (!watcher->isFinished() && timeout > 0) {
            watcher->future().cancel();
            throw std::runtime_error("AsyncTaskRunner task timeout");
        }
    }

    static void runAndWait(TaskFunc task)
    {
        QFuture<void> future = QtConcurrent::run(asyncTaskThreadPool(), task);
        future.waitForFinished();
    }
};

}  // namespace loading
}  // namespace ais

#endif  // ASYNCTASKHELPER_H
