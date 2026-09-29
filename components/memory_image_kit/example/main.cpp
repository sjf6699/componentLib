#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "demovm.h"
#include "memory_image_kit.h"

int main(int argc, char* argv[])
{
    QGuiApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;

    // 注册 ImagePainterItem / ImageSourceAdapter，并注入 MemoryImageStore
    ais::imgkit::registerTypes(&engine);

    DemoVm demoVm;
    engine.rootContext()->setContextProperty("DemoVm", &demoVm);

    engine.load(QUrl(QStringLiteral("qrc:/main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    return app.exec();
}
