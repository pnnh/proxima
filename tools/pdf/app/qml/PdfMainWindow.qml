import QtQuick 2.15
import QtQuick.Controls 2.5
import QtQuick.Dialogs
import QtQuick.Layouts 1.3
import MTPdf 1.0

// 独立 PDF 阅读器主窗口
ApplicationWindow {
    id: root
    width: 1000
    height: 760
    visible: true
    color: "#F3F3F3"

    property url currentSource: ""
    property string currentFileName: ""
    property string externalError: ""
    readonly property bool isEmptyPristine: currentSource.toString().length === 0 && externalError.length === 0

    title: currentFileName.length > 0 ? currentFileName + " - MTPdf" : "MTPdf"

    function openFileUrl(fileUrl, displayName) {
        externalError = "";
        currentSource = fileUrl;
        currentFileName = displayName || "";
    }

    function showError(message) {
        currentSource = "";
        currentFileName = "";
        externalError = message || qsTr("无法打开 PDF 文件");
    }

    FileDialog {
        id: openDialog
        title: qsTr("选择 PDF 文件")
        nameFilters: [qsTr("PDF 文件 (*.pdf)")]
        onAccepted: {
            const urlStr = selectedFile.toString();
            const cleanName = urlStr.split("/").pop();
            root.openFileUrl(selectedFile, decodeURIComponent(cleanName));
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        PdfToolBar {
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            z: 1
            viewer: pdfViewer
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            PdfViewer {
                id: pdfViewer
                anchors.fill: parent
                source: root.currentSource
                visible: root.currentSource.toString().length > 0 && root.externalError.length === 0
            }

            // 空状态或外部错误提示视图（窗口中央提示用户点击打开 PDF 文件）
            Column {
                anchors.centerIn: parent
                width: Math.min(parent.width - 48, 420)
                spacing: 14
                visible: root.currentSource.toString().length === 0 || root.externalError.length > 0

                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    visible: root.externalError.length > 0
                    text: root.externalError
                    font.pixelSize: 14
                    color: "#B42318"
                }

                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: root.externalError.length > 0
                          ? qsTr("请点击下方按钮重新选择本地 PDF 文件")
                          : qsTr("点击下方按钮打开本地 PDF 文件")
                    font.pixelSize: 15
                    color: "#555555"
                }

                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: qsTr("点击打开 PDF 文件")
                    onClicked: openDialog.open()
                }
            }
        }
    }
}
