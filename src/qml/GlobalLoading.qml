import QtQuick 2.15
import QtQml 2.15

/**
 * GlobalLoading.qml —— 全局 Loading 控件
 *
 * 核心机制：
 *   1. key 计数：_activeKey 单值持有，hide 必须带对 key 才生效，防并发误关。
 *   2. 200ms 防闪烁：短于 200ms 的操作不弹 loading。
 *   3. 5min 超时兜底：防止 loading 卡死不关。
 *
 * 控件层（下方的 LoadingRect）可替换为项目自带的 fullscreen loading。
 *
 * 用法（宿主 QML）：
 *   Loader { source: "qrc:/loading_kit/GlobalLoading.qml"; anchors.fill: parent }
 *
 * 与 LoadingVm 的连接由本文件内部 Connections 自动建立。
 */
Item {
    id: root

    property var loadingParent: parent
    property int loadingWidth: 1920
    property int loadingHeight: 1080

    property var _activeKey: null
    property string _message: ""

    function show(key, msg) {
        if (_activeKey !== null) {
            if (_activeKey === key) _message = msg || ""
            return
        }
        _activeKey = key
        _message = msg || ""
    }

    function hide(key) {
        if (_activeKey === null) return
        if (_activeKey !== key) return
        _activeKey = null
        _message = ""
    }

    function updateMessage(key, msg) {
        if (_activeKey !== key) return
        _message = msg || ""
    }

    function reset() {
        _activeKey = null
        _message = ""
        loadingWidget.visible = false
    }

    Connections {
        target: LoadingVm
        function onRequestShow(key, msg)          { root.show(key, msg) }
        function onRequestHide(key)               { root.hide(key) }
        function onRequestUpdateMessage(key, msg) { root.updateMessage(key, msg) }
        function onRequestReset()                 { root.reset() }
    }

    // ---- 控件层：可替换为项目自带的全屏 loading ----
    Rectangle {
        id: loadingWidget
        parent: root.loadingParent
        anchors.fill: parent        // 填充实际遮罩区域，转圈/文字自然居中
        z: 999
        visible: false
        color: "#88000000"

        // 200ms 防闪烁：_activeKey 持续非 null 才显示
        Timer {
            id: showDelayTimer
            interval: 200
            running: root._activeKey !== null && !loadingWidget.visible
            onTriggered: if (root._activeKey !== null) loadingWidget.visible = true
        }
        Binding on visible {
            value: false
            when: root._activeKey === null
            restoreMode: Binding.RestoreBinding
        }
        // 5min 超时兜底
        Timer {
            interval: 5 * 60 * 1000
            running: loadingWidget.visible
            onTriggered: root.reset()
        }

        Column {
            anchors.centerIn: parent
            spacing: 24

            // 简易旋转指示器（无 Controls 依赖）
            Rectangle {
                width: 56; height: 56; radius: 28
                anchors.horizontalCenter: parent.horizontalCenter
                color: "transparent"
                border.width: 5
                border.color: "#33ffffff"
                Rectangle {
                    width: 14; height: 14; radius: 7
                    color: "#ffffff"
                    x: parent.width / 2 - width / 2
                    y: 2
                }
                RotationAnimator on rotation {
                    from: 0; to: 360; duration: 900
                    loops: Animation.Infinite
                    running: loadingWidget.visible
                }
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root._message || qsTr("Loading...")
                color: "#ffffff"
                font.pixelSize: 22
            }
        }
    }
}
