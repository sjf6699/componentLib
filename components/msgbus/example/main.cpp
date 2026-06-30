#include "msgbus_kit.h"

#include <QCoreApplication>
#include <QDebug>
#include <QThread>
#include <QTimer>

using namespace Tool;

// 相机模块：跑在 worker 线程，订阅结果 + 提供 grab 调用
class Camera : public Object
{
    Q_OBJECT
public:
    explicit Camera(ObjType t = ObjType::Worker, QObject* p = nullptr) : Object(t, p) {}
    QString name() const override { return QStringLiteral("Camera"); }
    MSG_INIT
    {
        MSG_BIND("cam/result", onResult);
        MSG_BIND_INVOKE("cam/grab", [this](const QVariant& in) {
            Q_UNUSED(in);
            // 模拟 worker 线程处理耗时
            QThread::msleep(50);
            return QVariant(QStringLiteral("frame-from-worker"));
        });
    }
    void onResult(const QVariant& v) {
        qDebug() << "[Camera] thread:" << QThread::currentThread()->objectName()
                 << "got" << v.toString();
    }
};

// 视觉模块：跑在主线程，订阅结果 + 发起发布/调用
class Vision : public Object
{
    Q_OBJECT
public:
    explicit Vision(ObjType t = ObjType::Gui, QObject* p = nullptr) : Object(t, p) {}
    QString name() const override { return QStringLiteral("Vision"); }
    MSG_INIT
    {
        MSG_BIND("cam/result", onResult);
    }
    void onResult(const QVariant& v) {
        qDebug() << "[Vision] thread:" << QThread::currentThread()->objectName()
                 << "got" << v.toString();
    }
    Q_INVOKABLE void run() {
        qDebug() << "[Vision] run in thread:" << QThread::currentThread()->objectName();

        // 一对多广播：Camera(worker) 异步收到，Vision(自己,主线程) 同步收到
        publish("cam/result", QStringLiteral("image-42"));

        // 跨线程同步调用：阻塞等待 worker 线程的 grab 返回
        auto resp = invoke("cam/grab", QVariant(), 3000);
        qDebug() << "[Vision] invoke grab -> ok:" << resp.ok()
                 << "value:" << resp.value.toString();

        // 无处理者：立即返回 NoHandler
        auto miss = invoke("cam/missing", QVariant(), 1000);
        qDebug() << "[Vision] invoke missing -> status:" << static_cast<int>(miss.status)
                 << "(0=Ok,1=NoHandler,2=Timeout)";

        emit done();
    }
signals:
    void done();
};

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    QThread::currentThread()->setObjectName("main");

    // Camera 跑在 worker 线程（堆分配，进程退出时回收，避免主线程析构违反亲和性）
    auto* cam = new Camera(ObjType::Worker);
    Vision vis(ObjType::Gui);

    Bus::instance()->startup();   // 触发各 init() 完成订阅

    // 延迟到事件循环启动后调用 run，让跨线程投递有事件循环可用
    QTimer::singleShot(0, &vis, [&vis]() { vis.run(); });
    QObject::connect(&vis, &Vision::done, &app, &QCoreApplication::quit);

    return app.exec();
}

#include "main.moc"
