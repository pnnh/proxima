import QtQuick 2.15

Rectangle {
    id: root
    color: "#FFFFFF"
    property var navigationSession: null
    property real zoomFactor: 1.0

    function zoomIn() { zoomFactor = Math.min(4.0, zoomFactor * 1.25); }
    function zoomOut() { zoomFactor = Math.max(0.25, zoomFactor / 1.25); }
    function zoomFit() { zoomFactor = 1.0; }

    Flickable {
        id: flick
        anchors.fill: parent
        anchors.margins: 12
        contentWidth: Math.max(width, preview.paintedWidth)
        contentHeight: Math.max(height, preview.paintedHeight)
        clip: true

        Image {
            id: preview
            anchors.centerIn: parent
            width: flick.width * root.zoomFactor
            height: flick.height * root.zoomFactor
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
}
