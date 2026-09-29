#include <QImage>
#include <QtTest>

#include "memory_image_kit.h"

using ais::imgkit::ImageSourceAdapter;
using ais::imgkit::ImageStore;
using ais::imgkit::MemoryManager;

class TestMemoryManager : public QObject
{
    Q_OBJECT
private slots:
    void newItemStartsAtOneAndIncrements();
    void getItemReturnsSamePointer();
    void deleteThenGetIsNull();
    void deleteReusesId();
    void imageStorePutGetRemove();
    void imageStoreRejectsNull();
    void adapterCopiesIndependently();
    void adapterZeroIndexClearsImage();
};

void TestMemoryManager::newItemStartsAtOneAndIncrements()
{
    struct Item {
        explicit Item(int x) : v(x) {}
        int v;
    };
    int a = -1;
    int b = -1;
    MemoryManager<Item>::Instance().NewItem(a, 10);
    MemoryManager<Item>::Instance().NewItem(b, 20);
    QCOMPARE(a, 1);
    QCOMPARE(b, 2);
    MemoryManager<Item>::Instance().DeleteItem(a);
    MemoryManager<Item>::Instance().DeleteItem(b);
}

void TestMemoryManager::getItemReturnsSamePointer()
{
    struct Item {
        explicit Item(int x) : v(x) {}
        int v;
    };
    int id = -1;
    Item* p = MemoryManager<Item>::Instance().NewItem(id, 42);
    QVERIFY(p);
    QCOMPARE(p->v, 42);
    QCOMPARE(MemoryManager<Item>::Instance().GetItem(id), p);
    MemoryManager<Item>::Instance().DeleteItem(id);
}

void TestMemoryManager::deleteThenGetIsNull()
{
    struct Item {
        explicit Item(int x) : v(x) {}
        int v;
    };
    int id = -1;
    MemoryManager<Item>::Instance().NewItem(id, 1);
    QVERIFY(MemoryManager<Item>::Instance().DeleteItem(id));
    QCOMPARE(MemoryManager<Item>::Instance().GetItem(id), nullptr);
    QVERIFY(!MemoryManager<Item>::Instance().DeleteItem(id));
}

void TestMemoryManager::deleteReusesId()
{
    struct Item {
        explicit Item(int x) : v(x) {}
        int v;
    };
    int first = -1;
    MemoryManager<Item>::Instance().NewItem(first, 1);
    MemoryManager<Item>::Instance().DeleteItem(first);
    int second = -1;
    MemoryManager<Item>::Instance().NewItem(second, 2);
    QCOMPARE(second, first);
    MemoryManager<Item>::Instance().DeleteItem(second);
}

void TestMemoryManager::imageStorePutGetRemove()
{
    QImage src(8, 4, QImage::Format_RGB32);
    src.fill(Qt::red);
    const int id = ImageStore::instance()->put(src);
    QVERIFY(id > 0);
    QImage* stored = ImageStore::instance()->get(id);
    QVERIFY(stored);
    QVERIFY(!stored->isNull());
    QCOMPARE(stored->size(), src.size());
    ImageStore::instance()->remove(id);
    QCOMPARE(ImageStore::instance()->get(id), nullptr);
}

void TestMemoryManager::imageStoreRejectsNull()
{
    QCOMPARE(ImageStore::instance()->put(QImage()), -1);
}

void TestMemoryManager::adapterCopiesIndependently()
{
    QImage src(6, 6, QImage::Format_Grayscale8);
    src.fill(128);
    const int id = ImageStore::instance()->put(src);
    QVERIFY(id > 0);

    ImageSourceAdapter adapter;
    adapter.setImageIndex(id);
    const QImage copy = adapter.getImage();
    QVERIFY(!copy.isNull());
    QCOMPARE(copy.size(), src.size());

    ImageStore::instance()->remove(id);
    QCOMPARE(ImageStore::instance()->get(id), nullptr);
    QVERIFY(!adapter.getImage().isNull());
}

void TestMemoryManager::adapterZeroIndexClearsImage()
{
    QImage src(4, 4, QImage::Format_RGB32);
    src.fill(Qt::blue);
    const int id = ImageStore::instance()->put(src);
    ImageSourceAdapter adapter;
    adapter.setImageIndex(id);
    QVERIFY(!adapter.getImage().isNull());
    adapter.setImageIndex(0);
    QVERIFY(adapter.getImage().isNull());
    ImageStore::instance()->remove(id);
}

QTEST_GUILESS_MAIN(TestMemoryManager)
#include "test_memory_manager.moc"
