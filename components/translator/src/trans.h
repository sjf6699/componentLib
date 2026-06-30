#ifndef TRANS_H
#define TRANS_H

#include <QHash>
#include <QObject>
#include <QReadWriteLock>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTranslator>

#include "translation_global.h"

class QQmlContext;
class QFileSystemWatcher;
class QTimer;

namespace Tool
{

/**
 * @brief 语言枚举(列索引便捷常量)。
 *
 * 值与 CSV 表头列顺序一致(zh_CN, zh_TW, en-US, ja_JP, vi_VN, es_AR)。
 * 仅作便捷索引;持久化配置请用 setCurrentLangCode() 传字符串代码,
 * 避免加语言/调序导致老配置错位。
 */
enum class Language {
    zh_CN = 0,
    zh_TW,
    en_US,
    ja_JP,
    vi_VN,
    es_AR,
};

/**
 * @brief 基于 CSV 的多语言翻译组件,继承 QTranslator。
 *
 * 两条查表路径:
 *   - C++ : trans("key")        命中返回译文,未命中返回原文并告警(每 key 一次)
 *   - QML : qsTr("key")         经 QTranslator::translate 路由,未命中返回空串(Qt 自动 fallback)
 *
 * 特性:
 *   - 全语言内存加载,切语言零 IO(rebuildProjection 仅投影当前列)
 *   - 目录扫描 + 手动追加;多文件按加载顺序后覆盖前
 *   - 缺 key / 重复 key / 加载失败 告警日志
 *   - 运行时热加载(QFileSystemWatcher + 去抖)
 *   - 线程安全:trans/translate 读锁,切语言/热加载写锁
 *
 * QML 刷新技巧:语言切换时 emit transStringChanged(),QML 绑定
 *   `qsTr("key") + trans.transString` 因 NOTIFY 重算,重新走 translate() 拿新译文。
 *   transString 始终为空串,不污染显示。
 */
class TRANSLATOR_EXPORT Trans : public QTranslator
{
    Q_OBJECT
    Q_PROPERTY(int currentLang READ currentLang WRITE setCurrentLang NOTIFY currentLangChanged)
    Q_PROPERTY(QString transString READ transString NOTIFY transStringChanged)
    Q_PROPERTY(QStringList languages READ languages NOTIFY languagesChanged)

public:
    static Trans* getInstance();

    /**
     * @brief 扫描目录下所有 *.csv 并加载(按文件名排序,后加载覆盖先加载)。
     * @return 成功加载的文件数。
     */
    int loadFromDir(const QString& dir);

    /**
     * @brief 手动追加单个 CSV 文件(后覆盖前)。
     */
    bool loadFile(const QString& path);

    /**
     * @brief QML 集成:installTranslator(this) + 注入 context 属性 "trans"。
     *        须在 QML 引擎 load 之前调用。
     */
    void beforeUiReady(QQmlContext* ctx);

    /**
     * @brief C++ 主入口。命中返回当前语言译文;未命中返回 source 原文并告警(每 key 一次)。
     */
    Q_INVOKABLE QString trans(const QString& source) const;

    /**
     * @brief QTranslator override,供 qsTr()/tr() 路由。
     *        命中返回译文;未命中返回空串(QTranslator 约定,Qt 自动 fallback 到 sourceText)。
     */
    QString translate(const char* context, const char* sourceText,
                      const char* disambiguation = nullptr, int n = -1) const override;

    int currentLang() const;
    const QString& transString() const; // 始终空串,刷新触发器
    QStringList languages() const;      // 表头解析出的语言代码
    QString currentLangCode() const;
    void setLogMissingKey(bool on);

public slots:
    void setCurrentLang(int lang);
    void setCurrentLangCode(const QString& code); // 字符串代码持久化用

signals:
    void currentLangChanged(int currentLang);
    void transStringChanged();
    void languagesChanged();
    void reloaded(); // 热加载后

private:
    Trans(QObject* parent = nullptr);
    ~Trans() override;
    Trans(const Trans&) = delete;
    Trans& operator=(const Trans&) = delete;

    void rebuildProjection(); // m_rawMap -> 当前语言 m_dataMap(写锁内调用)
    void ensureWatcher();     // 创建/刷新 QFileSystemWatcher
    void onFilesChanged();    // 去抖后重新加载全部文件

    int m_currentLang = 0;
    QStringList m_langCodes;
    QHash<QString, QStringList> m_rawMap; // 全语言内存: key -> 各语言译文
    QHash<QString, QString> m_dataMap;    // 当前语言投影: key -> 译文
    mutable QSet<QString> m_warnedKeys;   // 缺 key 去重告警
    QStringList m_csvFiles;
    QString m_transString; // 始终空串
    QQmlContext* m_ctx = nullptr;
    QFileSystemWatcher* m_watcher = nullptr;
    QTimer* m_debounce = nullptr;
    mutable QReadWriteLock m_lock;
    bool m_logMissingKey = true;
};

} // namespace Tool

#endif // TRANS_H
