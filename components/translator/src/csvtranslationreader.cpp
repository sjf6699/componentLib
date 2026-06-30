#include "csvtranslationreader.h"

#include <QDebug>
#include <QFile>
#include <QIODevice>
#include <QList>

namespace Tool
{

// 字符级状态机解析:支持引号包裹的逗号字段、"" 转义内部引号、引号内跨行。
static QList<QStringList> parseRecords(const QString& text)
{
    QList<QStringList> records;
    QStringList field;
    QString cur;
    bool inQuotes = false;
    bool fieldHasContent = false; // 当前字段是否已开始(区分空字段与未开始)

    const int n = text.size();
    for (int i = 0; i < n; ++i) {
        const QChar ch = text.at(i);
        if (inQuotes) {
            if (ch == QLatin1Char('"')) {
                if (i + 1 < n && text.at(i + 1) == QLatin1Char('"')) {
                    cur.append(QLatin1Char('"'));
                    ++i; // 跳过转义的第二个引号,for 头再 +1
                } else {
                    inQuotes = false;
                }
            } else {
                cur.append(ch);
            }
            continue;
        }
        if (ch == QLatin1Char('"')) {
            inQuotes = true;
            fieldHasContent = true;
        } else if (ch == QLatin1Char(',')) {
            field.append(cur);
            cur.clear();
            fieldHasContent = false;
        } else if (ch == QLatin1Char('\n')) {
            field.append(cur);
            cur.clear();
            records.append(field);
            field.clear();
            fieldHasContent = false;
        } else if (ch == QLatin1Char('\r')) {
            // 忽略(QIODevice::Text 已做 CRLF->LF 转换,此处兜底)
        } else {
            cur.append(ch);
            fieldHasContent = true;
        }
    }
    // 收尾:最后一行无换行时也要入表
    if (fieldHasContent || !cur.isEmpty() || !field.isEmpty()) {
        field.append(cur);
        records.append(field);
    }
    return records;
}

CsvParseResult CsvTranslationReader::parse(QIODevice* device)
{
    CsvParseResult result;
    if (!device->isOpen() && !device->open(QIODevice::ReadOnly | QIODevice::Text)) {
        result.error = QStringLiteral("cannot open device");
        return result;
    }
    const QString text = QString::fromUtf8(device->readAll());
    const QList<QStringList> records = parseRecords(text);

    // 定位表头:首个首字段为 "index" 的记录;否则取首个非空记录
    int headerIdx = -1;
    for (int i = 0; i < records.size(); ++i) {
        if (!records[i].isEmpty() && records[i][0] == QLatin1String("index")) {
            headerIdx = i;
            break;
        }
    }
    if (headerIdx < 0) {
        for (int i = 0; i < records.size(); ++i) {
            if (!records[i].isEmpty() && !(records[i].size() == 1 && records[i][0].isEmpty())) {
                headerIdx = i;
                break;
            }
        }
    }
    if (headerIdx < 0) {
        result.error = QStringLiteral("no header row found");
        return result;
    }
    const QStringList& header = records[headerIdx];
    if (header.size() < 2) {
        result.error = QStringLiteral("header has no language columns");
        return result;
    }
    result.langCodes = header.mid(1);
    const int langCount = result.langCodes.size();

    for (int i = headerIdx + 1; i < records.size(); ++i) {
        const QStringList& row = records[i];
        if (row.isEmpty() || (row.size() == 1 && row[0].isEmpty()))
            continue; // 空行
        const QString key = row[0];
        if (key.isEmpty())
            continue;
        QStringList vals;
        vals.reserve(langCount);
        for (int li = 0; li < langCount; ++li) {
            const int col = li + 1;
            vals.append(col < row.size() ? row[col] : QString()); // 缺列补空串
        }
        if (result.entries.contains(key))
            qWarning("CsvTranslationReader: duplicate key '%s' (record %d)", qPrintable(key),
                     i + 1);
        result.entries.insert(key, vals);
    }
    result.ok = true;
    return result;
}

CsvParseResult CsvTranslationReader::parse(const QString& path)
{
    CsvParseResult result;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        result.error = QStringLiteral("cannot open file: ") + path;
        return result;
    }
    return parse(&f);
}

} // namespace Tool
