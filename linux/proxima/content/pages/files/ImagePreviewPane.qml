import QtQuick 2.15

Rectangle {
    id: root
    color: "#FFFFFF"
    property var navigationSession: null

    Image {
        id: preview
        anchors.fill: parent
        anchors.margins: 12
        fillMode: Image.PreserveAspectFit
        asynchronous: true
        source: navigationSession ? navigationSession.imageUrl : ""
        onStatusChanged: {
            if (status === Image.Error && navigationSession) {
                navigationSession.reportError(qsTr("无法显示该图片"));
            }
        }
    }
}