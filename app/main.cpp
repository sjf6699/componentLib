#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "loading_kit.h"
#include "demovm.h"

int main(int argc, char *argv[])
{
    QGuiApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;

    // 注册 LoadingVm 到 QML（context property 方式，与 axi_editor 一致）
    // GlobalLoading.qml 通过 Connections 监听 LoadingVm 的 request* 信号。
    engine.rootContext()->setContextProperty(
        "LoadingVm", ais::loading::LoadingVm::instance());

    // 演示 VM
    DemoVm demoVm;
    engine.rootContext()->setContextProperty("DemoVm", &demoVm);

    engine.load(QUrl(QStringLiteral("qrc:/main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    return app.exec();
}
