import QtQuick 2.15

Rectangle {
    id: root
    color: "#FFFFFF"
    property var navigationSession: null

    Column {
        anchors.centerIn: parent
        spacing: 12
        width: Math.min(parent.width - 48, 420)

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WrapAnywhere
            font.pixelSize: 18
            font.bold: true
            color: "#222222"
            text: navigationSession ? navigationSession.fileInfoName : ""
        }
        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: 14
            color: "#555555"
            text: qsTr("大小：%1").arg(navigationSession ? navigationSession.fileInfoSizeText : "")
        }
        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: 14
            color: "#555555"
            text: qsTr("修改时间：%1").arg(navigationSession ? navigationSession.fileInfoModified : "")
        }
    }
}
