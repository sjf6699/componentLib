#ifndef CSVTRANSLATIONREADER_H
#define CSVTRANSLATIONREADER_H

#include <QHash>
#include <QIODevice>
#include <QString>
#include <QStringList>

namespace Tool
{

/**
 * @brief 单个 CSV 翻译文件的解析结果。
 *
 * langCodes: 表头解析出的语言代码(已去掉首列 index)。
 * entries  : key -> 各语言译文列表,顺序与 langCodes 一致;缺列补空串。
 *
 * 重复 key、缺列行在 parse 内部 qWarning 告警,不入结构(本组件不做独立校验工具)。
 */
struct CsvParseResult {
    QStringList langCodes;
    QHash<QString, QStringList> entries;
    bool ok = false;
    QString error;
};

/**
 * @brief RFC4180 风格 CSV 翻译文件解析器。
 *
 * 格式约定(与 axi_editor 现有 translation.csv 兼容):
 *   - 第 1 行: 注释(跳过)
 *   - 第 2 行: 列名,首列固定 "index",其余为语言代码(zh_CN,zh_TW,en-US,...)
 *   - 第 3 行起: 数据,首列 key,其余各语言译文
 *   - 字段含逗号/引号时用双引号包裹,内部引号用 "" 转义
 *   - UTF-8(无 BOM)
 *
 * 表头定位规则:取第一个首字段为 "index" 的记录为列名行;若不存在则取首个非空记录。
 */
class CsvTranslationReader
{
public:
    static CsvParseResult parse(const QString& path);
    static CsvParseResult parse(QIODevice* device);
};

} // namespace Tool

#endif // CSVTRANSLATIONREADER_H
