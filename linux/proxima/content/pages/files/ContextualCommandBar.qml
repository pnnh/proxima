import QtQuick 2.15
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3

Rectangle {
    id: root
    color: "#F7F7F7"
    border.color: "#E0E0E0"
    border.width: 1

    property string profile: "none"
    property var host: null  // FilesPage

    readonly property bool barVisible: profile !== "none" && profile.length > 0
    height: barVisible ? 36 : 0
    visible: height > 0
    clip: true

    function labelForProfile(p) {
        switch (p) {
        case "directory": return qsTr("目录");
        case "web": return qsTr("网页");
        case "textPreview": return qsTr("文本");
        case "imagePreview": return qsTr("图片");
        case "pdfPreview": return qsTr("PDF");
        case "fileInfo": return qsTr("文件");
        default: return "";
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        spacing: 6
        visible: root.barVisible

        Text {
            text: root.labelForProfile(root.profile)
            color: "#666666"
            font.pixelSize: 12
            Layout.alignment: Qt.AlignVCenter
        }

        Rectangle {
            width: 1
            height: 18
            color: "#D0D0D0"
            Layout.alignment: Qt.AlignVCenter
        }

        // --- directory P0 ---
        Row {
            spacing: 4
            visible: root.profile === "directory"
            Layout.alignment: Qt.AlignVCenter

            ToolButton {
                text: qsTr("新建文件夹")
                onClicked: if (host) host.cmdNewFolder()
            }
            ToolButton {
                text: qsTr("新建文本")
                onClicked: if (host) host.cmdNewTextFile()
            }
            ToolButton {
                text: qsTr("重命名")
                enabled: !!(host && host.cmdHasSingleSelection && host.cmdHasSingleSelection())
                onClicked: if (host) host.cmdRenameSelection()
            }
            ToolButton {
                text: qsTr("删除")
                enabled: !!(host && host.cmdHasSingleSelection && host.cmdHasSingleSelection())
                onClicked: if (host) host.cmdTrashSelection()
            }
        }

        // --- web ---
        Row {
            spacing: 4
            visible: root.profile === "web"
            Layout.alignment: Qt.AlignVCenter
            ToolButton { text: qsTr("缩小"); onClicked: if (host) host.cmdWebZoomOut() }
            ToolButton { text: qsTr("放大"); onClicked: if (host) host.cmdWebZoomIn() }
            ToolButton { text: qsTr("实际大小"); onClicked: if (host) host.cmdWebZoomReset() }
        }

        // --- text ---
        Row {
            spacing: 4
            visible: root.profile === "textPreview"
            Layout.alignment: Qt.AlignVCenter
            ToolButton { text: qsTr("缩小字号"); onClicked: if (host) host.cmdTextFontSmaller() }
            ToolButton { text: qsTr("增大字号"); onClicked: if (host) host.cmdTextFontLarger() }
            ToolButton { text: qsTr("重置字号"); onClicked: if (host) host.cmdTextFontReset() }
            ToolButton { text: qsTr("重命名"); onClicked: if (host) host.cmdRenameCurrent() }
        }

        // --- image ---
        Row {
            spacing: 4
            visible: root.profile === "imagePreview"
            Layout.alignment: Qt.AlignVCenter
            ToolButton { text: qsTr("缩小"); onClicked: if (host) host.cmdImageZoomOut() }
            ToolButton { text: qsTr("放大"); onClicked: if (host) host.cmdImageZoomIn() }
            ToolButton { text: qsTr("适应窗口"); onClicked: if (host) host.cmdImageZoomFit() }
            ToolButton { text: qsTr("重命名"); onClicked: if (host) host.cmdRenameCurrent() }
        }

        // --- fileInfo ---
        Row {
            spacing: 4
            visible: root.profile === "fileInfo"
            Layout.alignment: Qt.AlignVCenter
            ToolButton { text: qsTr("重命名"); onClicked: if (host) host.cmdRenameCurrent() }
        }

        // --- pdfPreview ---
        Row {
            spacing: 4
            visible: root.profile === "pdfPreview"
            Layout.alignment: Qt.AlignVCenter
            ToolButton { text: qsTr("缩小"); onClicked: if (host) host.cmdPdfZoomOut() }
            ToolButton { text: qsTr("放大"); onClicked: if (host) host.cmdPdfZoomIn() }
        }

        Item { Layout.fillWidth: true }

        ToolButton {
            id: hoverLookupBtn
            visible: typeof hoverLookupClient !== "undefined" && hoverLookupClient !== null
                     && (root.profile === "directory" || root.profile === "web"
                         || root.profile === "textPreview" || root.profile === "pdfPreview")
            checkable: true
            checked: hoverLookupClient ? hoverLookupClient.enabled : false
            text: qsTr("取词")
            Layout.alignment: Qt.AlignVCenter
            ToolTip.visible: hovered
            ToolTip.text: checked ? qsTr("关闭悬停取词") : qsTr("开启悬停取词")
            onToggled: if (hoverLookupClient) hoverLookupClient.enabled = checked
        }

        ToolButton {
            visible: root.profile === "pdfPreview"
            text: "\u2197"
            font.pixelSize: 15
            Layout.alignment: Qt.AlignVCenter
            ToolTip.visible: hovered
            ToolTip.text: qsTr("在独立窗口中打开")
            onClicked: if (host) host.cmdPdfOpenExternal()
        }
    }
}
