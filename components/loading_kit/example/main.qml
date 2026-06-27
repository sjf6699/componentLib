import QtQuick 2.15
import QtQuick.Window 2.15

Window {
    id: window
    width: 640; height: 480
    visible: true
    title: "LoadingKit Demo"

    Column {
        anchors.centerIn: parent
        spacing: 16

        Repeater {
            model: [
                { txt: "范式一: 阻塞取值 (LoadingGuard + runWithEventLoop)", act: "blocking" },
                { txt: "范式二: 真异步 (shared_ptr<LoadingGuard> + run)",   act: "async" },
                { txt: "范式三: QML 手动 (带唯一 key)",                       act: "manual" }
            ]
            delegate: Rectangle {
                width: 460; height: 48
                radius: 8
                color: ma.pressed ? "#4470b8" : "#5588cc"
                Text {
                    anchors.centerIn: parent
                    text: modelData.txt
                    color: "white"
                    font.pixelSize: 14
                }
                MouseArea {
                    id: ma
                    anchors.fill: parent
                    onClicked: {
                        if (modelData.act === "blocking") DemoVm.runBlocking()
                        else if (modelData.act === "async") DemoVm.runAsync()
                        else triggerManual()
                    }
                }
            }
        }
    }

    // 全局 Loading 控件，放在最后确保遮罩在最上层
    Loader {
        source: "qrc:/loading_kit/GlobalLoading.qml"
        anchors.fill: parent
    }

    // 范式三：QML 侧用唯一 key 手动控制（必须带 key，禁匿名）
    function triggerManual() {
        var key = "qml_" + Date.now()
        LoadingVm.show(key, "范式三: QML 手动控制中...")
        // 模拟 1.5s 异步操作完成后关闭
        var t = Qt.createQmlObject(
            'import QtQuick 2.0; Timer { interval: 1500; running: true; repeat: false }',
            window)
        t.triggered.connect(function() {
            t.destroy()
            LoadingVm.hide(key)
        })
    }
}
