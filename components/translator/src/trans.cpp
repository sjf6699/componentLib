#include "trans.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileSystemWatcher>
#include <QQmlContext>
#include <QReadLocker>
#include <QTimer>
#include <QWriteLocker>

#include "csvtranslationreader.h"

namespace Tool
{

Trans* Trans::getInstance()
{
    static Trans inst;
    return &inst;
}

Trans::Trans(QObject* parent) : QTranslator(parent) {}

Trans::~Trans() = default;

int Trans::loadFromDir(const QString& dir)
{
    QDir d(dir);
    if (!d.exists()) {
        qWarning("Trans: dir not exist '%s'", qPrintable(dir));
        return 0;
    }
    const QStringList files =
        d.entryList(QStringList() << QStringLiteral("*.csv"), QDir::Files, QDir::Name);
    int loaded = 0;
    for (const QString& f : files) {
        if (loadFile(d.absoluteFilePath(f)))
            ++loaded;
    }
    return loaded;
}

bool Trans::loadFile(const QString& path)
{
    const CsvParseResult r = CsvTranslationReader::parse(path);
    if (!r.ok) {
        qWarning("Trans: load failed '%s': %s", qPrintable(path), qPrintable(r.error));
        return false;
    }
    {
        QWriteLocker l(&m_lock);
        if (m_langCodes.isEmpty()) {
            m_langCodes = r.langCodes;
        } else if (r.langCodes != m_langCodes) {
            qWarning("Trans: langCodes mismatch in '%s'; align by column index", qPrintable(path));
        }
        for (auto it = r.entries.constBegin(); it != r.entries.constEnd(); ++it) {
            if (m_rawMap.contains(it.key()))
                qWarning("Trans: key '%s' overwritten by '%s'", qPrintable(it.key()),
                         qPrintable(path));
            m_rawMap.insert(it.key(), it.value());
        }
        rebuildProjection();
    }
    if (!m_csvFiles.contains(path))
        m_csvFiles.append(path);
    ensureWatcher();
    return true;
}

void Trans::beforeUiReady(QQmlContext* ctx)
{
    m_ctx = ctx;
    qApp->installTranslator(this);
    if (ctx)
        ctx->setContextProperty(QStringLiteral("trans"), this);
}

QString Trans::trans(const QString& source) const
{
    bool hitEmpty = false;
    {
        QReadLocker l(&m_lock);
        const auto it = m_dataMap.constFind(source);
        if (it != m_dataMap.constEnd()) {
            if (!it.value().isEmpty())
                return it.value();
            hitEmpty = true; // key 存在但该语言译文为空
        }
    }
    // 译文为空 或 未命中:fallback 到原文;仅未命中时告警
    if (!hitEmpty && m_logMissingKey && !m_warnedKeys.contains(source)) {
        m_warnedKeys.insert(source);
        qWarning("Trans: missing key '%s'", qPrintable(source));
    }
    return source;
}

QString Trans::translate(const char* context, const char* sourceText, const char* disambiguation,
                         int n) const
{
    Q_UNUSED(context);
    Q_UNUSED(disambiguation);
    Q_UNUSED(n);
    if (!sourceText)
        return QString();
    const QString key = QString::fromUtf8(sourceText);
    QReadLocker l(&m_lock);
    const auto it = m_dataMap.constFind(key);
    return it != m_dataMap.constEnd() ? it.value() : QString();
}

int Trans::currentLang() const
{
    QReadLocker l(&m_lock);
    return m_currentLang;
}

const QString& Trans::transString() const
{
    return m_transString;
}

QStringList Trans::languages() const
{
    QReadLocker l(&m_lock);
    return m_langCodes;
}

QString Trans::currentLangCode() const
{
    QReadLocker l(&m_lock);
    if (m_currentLang >= 0 && m_currentLang < m_langCodes.size())
        return m_langCodes.at(m_currentLang);
    return QString();
}

void Trans::setLogMissingKey(bool on)
{
    m_logMissingKey = on;
}

void Trans::setCurrentLang(int lang)
{
    {
        QWriteLocker l(&m_lock);
        if (m_langCodes.isEmpty()) {
            m_currentLang = qMax(0, lang);
            return;
        }
        if (lang < 0 || lang >= m_langCodes.size()) {
            qWarning("Trans: lang index %d out of range (langs=%d)", lang, m_langCodes.size());
            lang = 0;
        }
        if (lang == m_currentLang)
            return;
        m_currentLang = lang;
        rebuildProjection();
    }
    emit currentLangChanged(m_currentLang);
    emit transStringChanged();
}

void Trans::setCurrentLangCode(const QString& code)
{
    int idx;
    {
        QReadLocker l(&m_lock);
        idx = m_langCodes.indexOf(code);
    }
    if (idx < 0) {
        qWarning("Trans: unknown lang code '%s'", qPrintable(code));
        return;
    }
    setCurrentLang(idx);
}

void Trans::rebuildProjection()
{
    m_dataMap.clear();
    for (auto it = m_rawMap.constBegin(); it != m_rawMap.constEnd(); ++it) {
        m_dataMap.insert(it.key(), it.value().value(m_currentLang)); // value() 越界返回空串
    }
}

void Trans::ensureWatcher()
{
    if (!m_watcher) {
        m_watcher = new QFileSystemWatcher(this);
        m_debounce = new QTimer(this);
        m_debounce->setSingleShot(true);
        m_debounce->setInterval(200);
        connect(m_debounce, &QTimer::timeout, this, &Trans::onFilesChanged);
        connect(m_watcher, &QFileSystemWatcher::fileChanged, this,
                [this](const QString&) { m_debounce->start(); });
    }
    m_watcher->addPaths(m_csvFiles);
}

void Trans::onFilesChanged()
{
    QStringList files;
    {
        QReadLocker l(&m_lock);
        files = m_csvFiles;
    }
    QHash<QString, QStringList> newRaw;
    QStringList langCodes;
    for (const QString& path : files) {
        const CsvParseResult r = CsvTranslationReader::parse(path);
        if (!r.ok) {
            qWarning("Trans: reload failed '%s': %s", qPrintable(path), qPrintable(r.error));
            continue;
        }
        if (langCodes.isEmpty())
            langCodes = r.langCodes;
        for (auto it = r.entries.constBegin(); it != r.entries.constEnd(); ++it)
            newRaw.insert(it.key(), it.value());
    }
    {
        QWriteLocker l(&m_lock);
        if (!langCodes.isEmpty())
            m_langCodes = langCodes;
        m_rawMap = newRaw;
        m_warnedKeys.clear(); // 重新告警新缺失的 key
        rebuildProjection();
    }
    // 原子写后旧 watch 失效,重新监视
    if (m_watcher)
        m_watcher->addPaths(files);
    emit reloaded();
    emit transStringChanged();
}

} // namespace Tool
