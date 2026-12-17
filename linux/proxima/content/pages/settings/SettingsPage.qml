import QtQuick 2.15
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3

// 独立设置页面：全窗口展示，顶部带返回按钮
Rectangle {
    id: root
    color: "#F8F8F8"

    signal backRequested()

    readonly property var languageModes: ["system", "zh_CN", "en_US"]

    function syncFromManager() {
        if (typeof languageManager === "undefined" || !languageManager)
            return;
        const idx = languageModes.indexOf(languageManager.languageMode);
        if (idx >= 0 && languageCombo.currentIndex !== idx) {
            languageCombo.currentIndex = idx;
        }
    }

    Component.onCompleted: syncFromManager()

    Connections {
        target: (typeof languageManager !== "undefined") ? languageManager : null
        function onLanguageChanged() {
            root.syncFromManager();
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // 顶部导航栏
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 48
            color: "#F3F3F3"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 12

                ToolButton {
                    text: qsTr("← 返回")
                    onClicked: root.backRequested()
                }

                Text {
                    text: qsTr("设置")
                    font.pixelSize: 16
                    font.bold: true
                    color: "#222222"
                    Layout.alignment: Qt.AlignVCenter
                }

                Item { Layout.fillWidth: true }
            }

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 1
                color: "#E0E0E0"
            }
        }

        // 主体设置区域
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            Rectangle {
                anchors.top: parent.top
                anchors.topMargin: 28
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(parent.width - 48, 560)
                height: settingsForm.implicitHeight + 40
                radius: 8
                color: "#FFFFFF"
                border.color: "#E0E0E0"
                border.width: 1

                ColumnLayout {
                    id: settingsForm
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 20
                    spacing: 16

                    Text {
                        text: qsTr("通用")
                        font.pixelSize: 14
                        font.bold: true
                        color: "#333333"
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 16

                        Text {
                            text: qsTr("界面语言")
                            font.pixelSize: 13
                            color: "#222222"
                            Layout.preferredWidth: 140
                        }

                        ComboBox {
                            id: languageCombo
                            Layout.fillWidth: true
                            model: [
                                qsTr("跟随系统"),
                                "简体中文",
                                "English"
                            ]
                            onActivated: function(index) {
                                if (typeof languageManager !== "undefined" && languageManager
                                        && index >= 0 && index < root.languageModes.length) {
                                    languageManager.setLanguageMode(root.languageModes[index]);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
