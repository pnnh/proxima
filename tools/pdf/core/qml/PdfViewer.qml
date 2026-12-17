import QtQuick 2.15
import QtQuick.Controls 2.5
import QtQuick.Pdf

// 核心 PDF 阅读视图，供 MTProxima 内嵌预览与 MTPdf 独立窗口共同复用
Rectangle {
    id: root
    color: "#F3F3F3"
    clip: true

    property url source: ""
    property real zoomFactor: 1.0
    readonly property int status: pdfDoc.status
    readonly property string errorString: pdfDoc.error
    readonly property bool hasDocument: pdfDoc.status === PdfDocument.Ready && pdfDoc.pageCount > 0

    signal loadFailed(string message)

    function zoomIn() {
        zoomFactor = Math.min(4.0, zoomFactor * 1.25);
    }

    function zoomOut() {
        zoomFactor = Math.max(0.25, zoomFactor / 1.25);
    }

    function resetZoom() {
        zoomFactor = 1.0;
    }

    function relayout() {
        if (!root.hasDocument)
            return;
        tableView.forceLayout();
        if (tableView.contentWidth <= tableView.width + 1)
            tableView.contentX = 0;
        tableView.returnToBounds();
    }

    onSourceChanged: {
        zoomFactor = 1.0;
        tableView.contentX = 0;
        tableView.contentY = 0;
    }

    onZoomFactorChanged: {
        relayout();
    }

    PdfDocument {
        id: pdfDoc
        source: root.source

        onStatusChanged: (docStatus) => {
            if (docStatus === PdfDocument.Ready) {
                root.relayout();
            } else if (docStatus === PdfDocument.Error) {
                const detail = error && error.length > 0 ? error : qsTr("文件可能已损坏或格式无效");
                root.loadFailed(qsTr("无法打开 PDF 文件：%1").arg(detail));
            }
        }
    }

    TableView {
        id: tableView
        anchors.fill: parent
        clip: true
        visible: root.hasDocument
        model: root.hasDocument ? pdfDoc.pageCount : 0
        rowSpacing: 8
        boundsBehavior: Flickable.StopAtBounds

        readonly property PdfDocument pdfDocument: pdfDoc
        readonly property real zoom: root.zoomFactor

        columnWidthProvider: function(col) {
            if (!root.hasDocument)
                return 0;
            const scaledW = pdfDoc.maxPageWidth * root.zoomFactor;
            // 仅当页面实际宽于视口时才放宽列宽，否则严格等于视口宽度避免出现横向滚动条
            return scaledW > tableView.width ? (scaledW + 24) : tableView.width;
        }

        rowHeightProvider: function(row) {
            if (!root.hasDocument)
                return 0;
            return pdfDoc.pagePointSize(row).height * root.zoomFactor;
        }

        onWidthChanged: root.relayout()
        onHeightChanged: root.relayout()

        ScrollBar.vertical: ScrollBar {
            id: vscroll
            policy: ScrollBar.AsNeeded
        }

        ScrollBar.horizontal: ScrollBar {
            id: hscroll
            policy: tableView.contentWidth > tableView.width + 1
                    ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff
        }

        delegate: Item {
            id: pageHolder
            required property int index

            readonly property var tv: TableView.view
            readonly property var doc: tv ? tv.pdfDocument : null
            readonly property real scaleFactor: tv ? tv.zoom : 1.0
            readonly property size pageSize: doc ? doc.pagePointSize(pageHolder.index) : Qt.size(1, 1)

            Rectangle {
                id: paper
                color: "#FFFFFF"
                anchors.centerIn: parent
                width: pageHolder.pageSize.width * pageHolder.scaleFactor
                height: pageHolder.pageSize.height * pageHolder.scaleFactor

                PdfPageImage {
                    id: pageImg
                    anchors.fill: parent
                    document: pageHolder.doc
                    currentFrame: pageHolder.index
                    asynchronous: true
                    fillMode: Image.PreserveAspectFit
                    sourceSize.width: Math.max(1, Math.round(paper.width * Screen.devicePixelRatio))
                    sourceSize.height: 0
                }

                DragHandler {
                    id: textSelectionDrag
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.Stylus
                    target: null
                }

                TapHandler {
                    id: mouseClickHandler
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.Stylus
                }

                PdfSelection {
                    id: selection
                    anchors.fill: parent
                    document: pageHolder.doc
                    page: pageHolder.index
                    renderScale: pageHolder.scaleFactor
                    from: textSelectionDrag.centroid.pressPosition
                    to: textSelectionDrag.centroid.position
                    hold: !textSelectionDrag.active && !mouseClickHandler.pressed
                }

                // 不可见的只读悬停采样选区，用于无侵入提取 PDF 文本层词汇
                PdfSelection {
                    id: hoverSelection
                    visible: false
                    document: pageHolder.doc
                    page: pageHolder.index
                    renderScale: pageHolder.scaleFactor
                    hold: false
                }

                HoverHandler {
                    acceptedDevices: PointerDevice.Mouse
                    onPointChanged: {
                        if (typeof hoverLookupClient === "undefined" || !hoverLookupClient
                                || !hoverLookupClient.enabled
                                || textSelectionDrag.active || mouseClickHandler.pressed)
                            return;
                        const px = point.position.x;
                        const py = point.position.y;
                        hoverSelection.from = Qt.point(Math.max(0, px - 2), Math.max(0, py - 2));
                        hoverSelection.to = Qt.point(px + 2, py + 2);
                        let sampled = (hoverSelection.text || "").trim();
                        if (sampled.length === 0) {
                            hoverSelection.from = Qt.point(Math.max(0, px - 40), Math.max(0, py - 3));
                            hoverSelection.to = Qt.point(px + 40, py + 3);
                            sampled = (hoverSelection.text || "").trim();
                        }
                        if (sampled.length === 0) {
                            hoverLookupClient.cancelHover();
                            return;
                        }
                        const gp = paper.mapToGlobal(px, py);
                        hoverLookupClient.reportHover(
                                    sampled, Math.floor(sampled.length / 2),
                                    Math.round(gp.x), Math.round(gp.y), "pdf");
                    }
                    onHoveredChanged: {
                        if (!hovered && typeof hoverLookupClient !== "undefined"
                                && hoverLookupClient) {
                            hoverLookupClient.cancelHover();
                        }
                    }
                }
            }
        }
    }

    // 加载失败时的居中错误提示，避免出现无反馈白屏
    Column {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 420)
        spacing: 8
        visible: pdfDoc.status === PdfDocument.Error

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("无法打开 PDF 文件")
            font.pixelSize: 16
            font.bold: true
            color: "#B42318"
        }

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: pdfDoc.error && pdfDoc.error.length > 0
                  ? pdfDoc.error
                  : qsTr("文件可能不存在、无读取权限或已损坏。")
            font.pixelSize: 13
            color: "#666666"
        }
    }
}
