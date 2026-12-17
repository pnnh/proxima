import QtQuick 2.15

// MTProxima 主窗口内嵌 PDF 预览适配器
Rectangle {
    id: root
    color: "#FFFFFF"

    property var navigationSession: null

    function zoomIn() {
        viewer.zoomIn();
    }

    function zoomOut() {
        viewer.zoomOut();
    }

    PdfViewer {
        id: viewer
        anchors.fill: parent
        source: navigationSession ? navigationSession.pdfUrl : ""

        onLoadFailed: function(message) {
            if (navigationSession) {
                navigationSession.reportError(message);
            }
        }

        onHasDocumentChanged: {
            if (hasDocument && navigationSession) {
                navigationSession.clearError();
            }
        }
    }
}
