import QtQuick 2.15
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3

// 早期统一 PDF 工具栏组件（独立窗口早期与内嵌模式保持一致）
Rectangle {
    id: root
    implicitHeight: 36
    height: 36
    clip: true
    color: "#F7F7F7"
    border.color: "#E0E0E0"
    border.width: 1

    property var viewer: null

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        spacing: 6

        Text {
            text: qsTr("PDF")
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

        ToolButton {
            text: qsTr("缩小")
            implicitHeight: 28
            topPadding: 0
            bottomPadding: 0
            Layout.alignment: Qt.AlignVCenter
            enabled: !!(root.viewer && root.viewer.hasDocument)
            onClicked: if (root.viewer && root.viewer.zoomOut) root.viewer.zoomOut()
        }

        ToolButton {
            text: qsTr("放大")
            implicitHeight: 28
            topPadding: 0
            bottomPadding: 0
            Layout.alignment: Qt.AlignVCenter
            enabled: !!(root.viewer && root.viewer.hasDocument)
            onClicked: if (root.viewer && root.viewer.zoomIn) root.viewer.zoomIn()
        }

        Item { Layout.fillWidth: true }
    }
}
