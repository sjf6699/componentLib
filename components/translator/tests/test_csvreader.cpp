#include <QBuffer>
#include <QByteArray>
#include <QtTest>

#include "translation_kit.h"

class TestCsvReader : public QObject
{
    Q_OBJECT
private slots:
    void testBasicParse();
    void testCommentHeader();
    void testQuotedField();
    void testEscapedQuote();
    void testMissingColumn();
    void testDuplicateKey();
    void testEmptyLines();
};

void TestCsvReader::testBasicParse()
{
    QByteArray data = "index,zh_CN,en-US\nhello,你好,Hello\n";
    QBuffer buf(&data);
    auto r = Tool::CsvTranslationReader::parse(&buf);
    QVERIFY(r.ok);
    QCOMPARE(r.langCodes, QStringList() << "zh_CN" << "en-US");
    QVERIFY(r.entries.contains("hello"));
    QCOMPARE(r.entries.value("hello"), QStringList() << "你好" << "Hello");
}

void TestCsvReader::testCommentHeader()
{
    // 第一行注释,第二行才 index
    QByteArray data = "V0.1 comment,zh,en\nindex,zh_CN,en-US\nk,中,EN\n";
    QBuffer buf(&data);
    auto r = Tool::CsvTranslationReader::parse(&buf);
    QVERIFY(r.ok);
    QCOMPARE(r.langCodes, QStringList() << "zh_CN" << "en-US");
    QCOMPARE(r.entries.value("k").at(0), QString("中"));
}

void TestCsvReader::testQuotedField()
{
    QByteArray data = "index,zh_CN,en-US\n\"a,b\",含逗号,\"has, comma\"\n";
    QBuffer buf(&data);
    auto r = Tool::CsvTranslationReader::parse(&buf);
    QVERIFY(r.ok);
    QVERIFY(r.entries.contains("a,b"));
    QCOMPARE(r.entries.value("a,b"), QStringList() << "含逗号" << "has, comma");
}

void TestCsvReader::testEscapedQuote()
{
    // 译文内含引号,用 "" 转义(en-US 列)
    QByteArray data = "index,zh_CN,en-US\nq,中,\"He said \"\"hi\"\"\"\n";
    QBuffer buf(&data);
    auto r = Tool::CsvTranslationReader::parse(&buf);
    QVERIFY(r.ok);
    QCOMPARE(r.entries.value("q").at(1), QString("He said \"hi\""));
}

void TestCsvReader::testMissingColumn()
{
    // 缺 en-US 列,补空串
    QByteArray data = "index,zh_CN,en-US\nshort,只有一列\n";
    QBuffer buf(&data);
    auto r = Tool::CsvTranslationReader::parse(&buf);
    QVERIFY(r.ok);
    QCOMPARE(r.entries.value("short").size(), 2);
    QCOMPARE(r.entries.value("short").at(1), QString());
}

void TestCsvReader::testDuplicateKey()
{
    QByteArray data = "index,zh_CN,en-US\ndup,A,A1\ndup,B,B1\n";
    QBuffer buf(&data);
    auto r = Tool::CsvTranslationReader::parse(&buf);
    QVERIFY(r.ok);
    // 后覆盖前
    QCOMPARE(r.entries.value("dup"), QStringList() << "B" << "B1");
}

void TestCsvReader::testEmptyLines()
{
    QByteArray data = "index,zh_CN,en-US\n\nk,中,EN\n\n";
    QBuffer buf(&data);
    auto r = Tool::CsvTranslationReader::parse(&buf);
    QVERIFY(r.ok);
    QCOMPARE(r.entries.size(), 1);
    QVERIFY(r.entries.contains("k"));
}

QTEST_GUILESS_MAIN(TestCsvReader)
#include "test_csvreader.moc"
