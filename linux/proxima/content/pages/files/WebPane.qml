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

        property point lastHoverPos: Qt.point(0, 0)

        Timer {
            id: webHoverTimer
            interval: 200
            repeat: false
            onTriggered: {
                if (typeof hoverLookupClient === "undefined" || !hoverLookupClient
                        || !hoverLookupClient.enabled)
                    return;
                const px = Math.round(webView.lastHoverPos.x);
                const py = Math.round(webView.lastHoverPos.y);
                const js = "(function(){try{var r=document.caretRangeFromPoint("
                           + px + "," + py
                           + ");if(r&&r.startContainer&&r.startContainer.nodeType===3){return{text:r.startContainer.textContent||'',offset:r.startOffset||0};}}catch(e){}return null;})();";
                webView.runJavaScript(js, function(res) {
                    if (!res || !res.text || res.text.length === 0) {
                        hoverLookupClient.cancelHover();
                        return;
                    }
                    const full = res.text;
                    const off = Math.max(0, Math.min(full.length, res.offset || 0));
                    const start = Math.max(0, off - 160);
                    const end = Math.min(full.length, off + 160);
                    const snippet = full.slice(start, end);
                    const gp = webView.mapToGlobal(px, py);
                    hoverLookupClient.reportHover(
                                snippet, off - start, Math.round(gp.x), Math.round(gp.y), "web");
                });
            }
        }

        HoverHandler {
            acceptedDevices: PointerDevice.Mouse
            onPointChanged: {
                if (typeof hoverLookupClient === "undefined" || !hoverLookupClient
                        || !hoverLookupClient.enabled)
                    return;
                webView.lastHoverPos = point.position;
                webHoverTimer.restart();
            }
            onHoveredChanged: {
                if (!hovered) {
                    webHoverTimer.stop();
                    if (typeof hoverLookupClient !== "undefined" && hoverLookupClient)
                        hoverLookupClient.cancelHover();
                }
            }
        }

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
