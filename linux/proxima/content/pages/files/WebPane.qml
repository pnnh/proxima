import QtQuick
import QtWebEngine

Item {
    id: webPane
    property var navigationSession: null
    property real zoomFactor: 1.0
    function zoomIn() { zoomFactor = Math.min(3.0, zoomFactor + 0.1); }
    function zoomOut() { zoomFactor = Math.max(0.3, zoomFactor - 0.1); }
    function zoomReset() { zoomFactor = 1.0; }

    WebEngineView {
        zoomFactor: webPane.zoomFactor
        id: webView
        anchors.fill: parent
        url: navigationSession && navigationSession.contentKind === "web"
             ? navigationSession.currentPath : ""

        onLoadingChanged: function (loadRequest) {
            if (!navigationSession)
                return;
            if (loadRequest.status === WebEngineView.LoadFailedStatus) {
                navigationSession.reportError(qsTr("网页加载失败"));
            } else if (loadRequest.status === WebEngineView.LoadSucceededStatus) {
                navigationSession.clearError();
            }
        }

        onUrlChanged: {
            if (!navigationSession)
                return;
            if (navigationSession.contentKind !== "web")
                return;
            const u = url.toString();
            if (u && u !== navigationSession.currentPath)
                navigationSession.noteWebUrl(u);
        }
    }

    Connections {
        target: navigationSession
        function onCurrentPathChanged() {
            if (!navigationSession || navigationSession.contentKind !== "web")
                return;
            const target = navigationSession.currentPath;
            if (webView.url.toString() !== target)
                webView.url = target;
        }
        function onWebReloadRequested() {
            webView.reload();
        }
    }

    Component.onCompleted: {
        if (navigationSession && navigationSession.contentKind === "web"
                && navigationSession.currentPath.length > 0) {
            webView.url = navigationSession.currentPath;
        }
    }
}
