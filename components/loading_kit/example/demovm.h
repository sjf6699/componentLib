#ifndef DEMOVM_H
#define DEMOVM_H

#include <QObject>
#include <QVariant>

#include "loading_kit.h"

/**
 * @brief 演示三种 Loading 范式的 ViewModel。
 */
class DemoVm : public QObject
{
    Q_OBJECT
public:
    explicit DemoVm(QObject *parent = nullptr) : QObject(parent) {}

    /// 范式一：LoadingGuard 局部变量 + runWithEventLoop（阻塞取值）
    Q_INVOKABLE void runBlocking()
    {
        ais::loading::LoadingGuard guard(QStringLiteral("范式一: 阻塞取值中..."));
        auto ret = ais::loading::AsyncTaskRunner<QVariant>::runWithEventLoop(
            []() -> QVariant {
                QThread::sleep(2);  // 模拟 2s 重活
                return QVariant(42);
            }, 10000);
        qDebug("范式一完成, result = %s", ret.toString().toUtf8().constData());
    }

    /// 范式二：shared_ptr<LoadingGuard> + run（真异步，完成回调关）
    Q_INVOKABLE void runAsync()
    {
        auto guard = std::make_shared<ais::loading::LoadingGuard>(
            QStringLiteral("范式二: 真异步中..."));
        ais::loading::AsyncTaskRunner<void>::run(
            []() { QThread::sleep(3); },  // 工作线程
            [guard]() {                   // 主线程回调
                guard->hide();
                qDebug("范式二完成");
            });
    }
};

#endif  // DEMOVM_H
