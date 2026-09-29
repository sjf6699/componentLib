import QtQuick 2.15
import QtQuick.Window 2.15
import MemoryImageKit 1.0

Window {
    id: window
    width: 640; height: 420
    visible: true
    title: "MemoryImageKit Demo"
    color: "#1b1d22"

    Column {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 16

        Text {
            text: "C++ ImageStore.put → QML ImagePainterItem"
            color: "#e8eaed"
            font.pixelSize: 18
        }

        Text {
            text: "灰度图上传前会转 RGB32，避免部分 GPU 驱动把 8bit 当 RGB 解。"
            color: "#9aa0a6"
            font.pixelSize: 13
        }

        Flow {
            width: parent.width
            spacing: 12

            Repeater {
                model: DemoVm.imageIds
                Rectangle {
                    width: 140; height: 110
                    color: "#2a2d34"
                    radius: 6
                    border.color: "#3c4048"

                    ImagePainterItem {
                        anchors.fill: parent
                        anchors.margins: 8
                        fillMode: ImagePainterItem.PreserveAspectFit
                        source: ImageSourceAdapter { imageIndex: modelData }
                    }

                    Text {
                        anchors.bottom: parent.bottom
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottomMargin: 4
                        text: "id " + modelData
                        color: "#c5c8ce"
                        font.pixelSize: 11
                    }
                }
            }
        }

        Row {
            spacing: 10
            Repeater {
                model: [
                    { txt: "重新入库", act: "seed" },
                    { txt: "替换最后一张", act: "replace" },
                    { txt: "删除最后一张", act: "remove" }
                ]
                Rectangle {
                    width: 140; height: 36; radius: 6
                    color: ma.pressed ? "#4470b8" : "#5588cc"
                    Text {
                        anchors.centerIn: parent
                        text: modelData.txt
                        color: "white"
                        font.pixelSize: 13
                    }
                    MouseArea {
                        id: ma
                        anchors.fill: parent
                        onClicked: {
                            if (modelData.act === "seed") DemoVm.seed()
                            else if (modelData.act === "replace") DemoVm.replaceLast()
                            else DemoVm.removeLast()
                        }
                    }
                }
            }
        }
    }
}
