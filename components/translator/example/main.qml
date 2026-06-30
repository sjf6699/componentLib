import QtQuick 2.15
import QtQuick.Window 2.15

Window {
    id: window
    width: 520; height: 360
    visible: true
    title: "Translator Demo"

    Column {
        anchors.centerIn: parent
        spacing: 20

        // QML 路径:qsTr 经 QTranslator::translate 路由;+ trans.transString 触发切语言刷新
        Text {
            text: qsTr("greeting") + trans.transString
            font.pixelSize: 28
            horizontalAlignment: Text.AlignHCenter
            width: parent.width
        }

        Text {
            text: qsTr("farewell") + trans.transString
            font.pixelSize: 20
            horizontalAlignment: Text.AlignHCenter
            width: parent.width
        }

        // C++ 路径 + 占位符 %1
        Text {
            text: DemoVm.cppTrans("item_count").arg(42) + trans.transString
            font.pixelSize: 16
            horizontalAlignment: Text.AlignHCenter
            width: parent.width
        }

        // 含逗号的 key(验证引号字段解析)
        Text {
            text: qsTr("comma, field") + trans.transString
            font.pixelSize: 16
            horizontalAlignment: Text.AlignHCenter
            width: parent.width
            color: "gray"
        }

        // 空译文 fallback(切到 en-US/ja_JP 时显示 key 本身)
        Text {
            text: qsTr("missing_demo") + trans.transString
            font.pixelSize: 14
            horizontalAlignment: Text.AlignHCenter
            width: parent.width
            color: "red"
        }

        // 语言切换按钮(动态生成,绑定 trans.languages)
        Row {
            spacing: 8
            layoutDirection: Qt.LeftToRight
            Repeater {
                model: trans.languages
                Rectangle {
                    width: 84; height: 36; radius: 6
                    color: ma.pressed ? "#4470b8"
                                      : (trans.currentLang === index ? "#5588cc" : "#cccccc")
                    Text {
                        anchors.centerIn: parent
                        text: modelData
                        color: "white"
                        font.pixelSize: 13
                    }
                    MouseArea {
                        id: ma
                        anchors.fill: parent
                        onClicked: trans.setCurrentLang(index)
                    }
                }
            }
        }
    }
}
