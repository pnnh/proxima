import QtQuick
import QtQuick.Window

Window {
    id: mainWindow
    objectName: "mainWindow"

    title: qsTr("希波万象")
    visible: true
    width: 1280
    height: 800
    minimumWidth: 1024
    minimumHeight: 720
    maximumWidth: 4096
    maximumHeight: 4096

    function syncHoverAnchor() {
        if (typeof hoverLookupClient !== "undefined" && hoverLookupClient)
            hoverLookupClient.updateAnchor(x, y, width, height);
    }

    Component.onCompleted: {
        setX(Screen.width / 2 - width / 2)
        setY(Screen.height / 2 - height / 2)
        x = Screen.width / 2 - width / 2
        y = Screen.height / 2 - height / 2
        syncHoverAnchor()
    }

    onXChanged: syncHoverAnchor()
    onYChanged: syncHoverAnchor()
    onWidthChanged: syncHoverAnchor()
    onHeightChanged: syncHoverAnchor()
    onVisibilityChanged: {
        if ((visibility === Window.Minimized || visibility === Window.Hidden)
                && typeof hoverLookupClient !== "undefined" && hoverLookupClient) {
            hoverLookupClient.cancelHover();
        }
    }

    App {
        id: app

        anchors.fill: parent
    }
}
