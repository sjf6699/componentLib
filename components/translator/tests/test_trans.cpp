#include <QTemporaryFile>
#include <QtTest>

#include "translation_kit.h"

class TestTrans : public QObject
{
    Q_OBJECT
private slots:
    void testTransHitAndMiss();
    void testEmptyTranslationFallback();
    void testSwitchLang();
    void testTranslateOverride();
    void testSetLangCode();

private:
    // 写一个临时 CSV 并装入单例;返回文件路径(随测试结束自动删除)
    QString loadTemp(const QByteArray& csv);
};

QString TestTrans::loadTemp(const QByteArray& csv)
{
    auto* tmp = new QTemporaryFile(this);
    tmp->setAutoRemove(true);
    tmp->open();
    tmp->write(csv);
    tmp->close();
    QString path = tmp->fileName();
    Tool::Trans::getInstance()->loadFile(path);
    return path;
}

void TestTrans::testTransHitAndMiss()
{
    loadTemp("index,zh_CN,en-US\nhello,你好,Hello\n");
    Tool::Trans* t = Tool::Trans::getInstance();
    t->setCurrentLang(0); // zh_CN
    QCOMPARE(t->trans("hello"), QString("你好"));
    // 未命中返回原文
    QCOMPARE(t->trans("not_exist"), QString("not_exist"));
}

void TestTrans::testEmptyTranslationFallback()
{
    // en-US 译文为空,fallback 到原文(key)
    loadTemp("index,zh_CN,en-US\nk,中,\n");
    Tool::Trans* t = Tool::Trans::getInstance();
    t->setCurrentLangCode("en-US");
    QCOMPARE(t->trans("k"), QString("k"));
    // zh_CN 有译文
    t->setCurrentLangCode("zh_CN");
    QCOMPARE(t->trans("k"), QString("中"));
}

void TestTrans::testSwitchLang()
{
    loadTemp("index,zh_CN,en-US\nhi,你好,Hi\n");
    Tool::Trans* t = Tool::Trans::getInstance();
    t->setCurrentLang(0);
    QCOMPARE(t->trans("hi"), QString("你好"));
    t->setCurrentLang(1);
    QCOMPARE(t->trans("hi"), QString("Hi"));
    // 切回零 IO,仅投影
    t->setCurrentLang(0);
    QCOMPARE(t->trans("hi"), QString("你好"));
}

void TestTrans::testTranslateOverride()
{
    loadTemp("index,zh_CN,en-US\nok,确定,OK\n");
    Tool::Trans* t = Tool::Trans::getInstance();
    t->setCurrentLangCode("en-US");
    // 命中返回译文
    QCOMPARE(t->translate("anyCtx", "ok"), QString("OK"));
    // 未命中返回空串(QTranslator 约定,Qt 自动 fallback)
    QCOMPARE(t->translate("anyCtx", "nope"), QString());
}

void TestTrans::testSetLangCode()
{
    loadTemp("index,zh_CN,en-US\nx,中,EN\n");
    Tool::Trans* t = Tool::Trans::getInstance();
    t->setCurrentLangCode("en-US");
    QCOMPARE(t->currentLangCode(), QString("en-US"));
    QCOMPARE(t->trans("x"), QString("EN"));
    // 未知代码:不切换
    t->setCurrentLangCode("zh_CN");
    t->setCurrentLangCode("xx_XX");
    QCOMPARE(t->currentLangCode(), QString("zh_CN"));
}

QTEST_GUILESS_MAIN(TestTrans)
#include "test_trans.moc"
