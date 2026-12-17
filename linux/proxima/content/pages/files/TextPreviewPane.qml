import QtQuick 2.15
import QtQuick.Controls 2.5

Rectangle {
    id: root
    color: "#FFFFFF"
    property var navigationSession: null
    property int fontPixelSize: 14

    function bumpFont(delta) {
        fontPixelSize = Math.max(10, Math.min(36, fontPixelSize + delta));
    }
    function resetFont() { fontPixelSize = 14; }

    Text {
        id: truncateHint
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 12
        visible: navigationSession && navigationSession.previewTruncated
        height: visible ? implicitHeight : 0
        color: "#856404"
        text: qsTr("文件较大，仅显示前 512 KB")
        wrapMode: Text.WordWrap
    }

    ScrollView {
        anchors.top: truncateHint.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 12
        anchors.topMargin: truncateHint.visible ? 8 : 12
        clip: true

        TextArea {
            id: previewTextArea
            readOnly: true
            wrapMode: TextEdit.Wrap
            selectByMouse: true
            width: parent.width
            font.pixelSize: root.fontPixelSize
            text: navigationSession ? navigationSession.previewText : ""
            background: Rectangle { color: "transparent" }

            HoverHandler {
                acceptedDevices: PointerDevice.Mouse
                onPointChanged: {
                    if (typeof hoverLookupClient === "undefined" || !hoverLookupClient
                            || !hoverLookupClient.enabled)
                        return;
                    const txt = previewTextArea.text;
                    if (!txt || txt.length === 0) {
                        hoverLookupClient.cancelHover();
                        return;
                    }
                    const pos = previewTextArea.positionAt(point.position.x, point.position.y);
                    const start = Math.max(0, pos - 160);
                    const end = Math.min(txt.length, pos + 160);
                    const snippet = txt.slice(start, end);
                    const gp = previewTextArea.mapToGlobal(point.position.x, point.position.y);
                    hoverLookupClient.reportHover(
                                snippet, pos - start, Math.round(gp.x), Math.round(gp.y), "text");
                }
                onHoveredChanged: {
                    if (!hovered && typeof hoverLookupClient !== "undefined" && hoverLookupClient)
                        hoverLookupClient.cancelHover();
                }
            }
        }
    }
}
