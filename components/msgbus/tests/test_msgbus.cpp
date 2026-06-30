#include "msgbus_kit.h"

#include <QtTest>
#include <QEventLoop>
#include <QTimer>
#include <QList>

#include <atomic>
#include <thread>
#include <vector>

using namespace Tool;

// 测试用模块：订阅 t/notify，提供 t/invoke 处理者（返回值 *2）
class TestModule : public Object
{
    Q_OBJECT
public:
    int notifyCount = 0;
    int lastPayload = 0;
    MSG_INIT
    {
        MSG_BIND("t/notify", onNotify);
        MSG_BIND_INVOKE("t/invoke", [this](const QVariant& v) {
            return QVariant(v.toInt() * 2);
        });
    }
    void onNotify(const QVariant& v) {
        ++notifyCount;
        lastPayload = v.toInt();
    }
    QString name() const override { return QStringLiteral("TestModule"); }
};

// 并发测试用：可绑任意 topic，原子计数命中次数
class Counter : public Object
{
    Q_OBJECT
public:
    std::atomic<int> count{0};
    void bindTo(const QString& topic) {
        bind(topic, [this](const QVariant&){ count.fetch_add(1, std::memory_order_relaxed); });
    }
    QString name() const override { return QStringLiteral("Counter"); }
    void init() override {}
};

class TestMsgBus : public QObject
{
    Q_OBJECT
private slots:
    void testPublishSubscribe();
    void testInvoke();
    void testInvokeNoHandler();
    void testLifecycle();
    void testConcurrent();
};

void TestMsgBus::testPublishSubscribe()
{
    TestModule s;
    Bus::instance()->startup();
    s.publish("t/notify", 5);   // 自己订阅自己发
    QCOMPARE(s.notifyCount, 1);
    QCOMPARE(s.lastPayload, 5);
}

void TestMsgBus::testInvoke()
{
    TestModule s;
    Bus::instance()->startup();
    auto resp = s.invoke("t/invoke", 21, 3000);
    QVERIFY(resp.ok());
    QCOMPARE(resp.value.toInt(), 42);
}

void TestMsgBus::testInvokeNoHandler()
{
    TestModule s;
    Bus::instance()->startup();
    auto resp = s.invoke("t/nope", 0, 1000);
    QCOMPARE(resp.status, InvokeStatus::NoHandler);
}

void TestMsgBus::testLifecycle()
{
    // 模块析构后，其订阅应被清理，后续 publish 不触碰已销毁对象。
    TestModule* s = new TestModule();
    Bus::instance()->startup();
    s->publish("t/notify", 1);
    QCOMPARE(s->notifyCount, 1);
    delete s;

    TestModule other;
    Bus::instance()->startup();
    other.publish("t/notify", 2);   // s 已注销，不应崩溃
    QVERIFY(true);
}

// 并发正确性：多线程并发 publish 不同 topic（分桶锁下并行），
// 订阅者在主线程、跨线程异步投递；跑事件循环处理后验证计数不丢不串。
void TestMsgBus::testConcurrent()
{
    const int topicCount = 8;
    const int perTopicMsgs = 20;
    const int threadCount = 4;

    QList<Counter*> subs;
    for (int i = 0; i < topicCount; ++i) {
        subs.append(new Counter());
    }
    Bus::instance()->startup();
    for (int i = 0; i < topicCount; ++i) {
        subs[i]->bindTo(QStringLiteral("c/topic/%1").arg(i));
    }

    auto worker = [&]() {
        for (int i = 0; i < topicCount; ++i) {
            const QString topic = QStringLiteral("c/topic/%1").arg(i);
            for (int m = 0; m < perTopicMsgs; ++m) {
                subs[0]->publish(topic, m);
            }
        }
    };

    std::vector<std::thread> threads;
    for (int t = 0; t < threadCount; ++t) {
        threads.emplace_back(worker);
    }
    for (auto& th : threads) {
        th.join();
    }

    // 跨线程投递到主线程队列，跑事件循环处理完
    QEventLoop loop;
    QTimer::singleShot(1000, &loop, &QEventLoop::quit);
    loop.exec();

    const int expected = threadCount * perTopicMsgs;
    for (int i = 0; i < topicCount; ++i) {
        QCOMPARE(subs[i]->count.load(), expected);
    }
    qDeleteAll(subs);
}

QTEST_GUILESS_MAIN(TestMsgBus)
#include "test_msgbus.moc"
