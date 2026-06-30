#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "demovm.h"
#include "translation_kit.h"

int main(int argc, char* argv[])
{
    QGuiApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QGuiApplication app(argc, argv);

    // 1. 加载翻译 CSV(示例从可执行目录下的 data/ 加载)
    Tool::Trans::getInstance()->loadFromDir(QCoreApplication::applicationDirPath() +
                                            QStringLiteral("/data"));

    // 2. 设默认语言(字符串代码持久化,避免枚举序号错位)
    Tool::Trans::getInstance()->setCurrentLangCode(QStringLiteral("zh_CN"));

    QQmlApplicationEngine engine;

    // 3. installTranslator + 注入 "trans" context 属性(须在 load 之前)
    Tool::Trans::getInstance()->beforeUiReady(engine.rootContext());

    engine.rootContext()->setContextProperty("DemoVm", new DemoVm());

    engine.load(QUrl(QStringLiteral("qrc:/main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    return app.exec();
}
