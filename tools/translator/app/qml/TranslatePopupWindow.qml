import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

// 独立取词翻译窗口（单窗口竖向默认尺寸 320x440）
ApplicationWindow {
    id: root
    width: 320
    height: 440
    minimumWidth: 260
    minimumHeight: 320
    visible: true
    color: "#F8F9FA"
    title: qsTr("取词翻译 - MTTranslate")

    // 始终置顶与无边框自定义标题栏；跟随鼠标被动展示时不抢占前台应用焦点
    flags: Qt.Window
           | Qt.FramelessWindowHint
           | Qt.WindowStaysOnTopHint
           | (lookupController.mode === "follow_mouse" && !searchInput.activeFocus
              ? Qt.WindowDoesNotAcceptFocus
              : 0)

    Rectangle {
        anchors.fill: parent
        color: "transparent"
        border.color: "#D0D7DE"
        border.width: 1
        z: 100
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 1
        spacing: 0

        // ── 顶部紧凑标题栏（按住拖动位置，点击隐藏）─────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 34
            color: "#ECEFF4"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 6
                spacing: 6

                Text {
                    Layout.fillWidth: true
                    text: qsTr("取词翻译")
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    color: "#1F2328"
                    elide: Text.ElideRight

                    MouseArea {
                        anchors.fill: parent
                        acceptedButtons: Qt.LeftButton
                        cursorShape: Qt.OpenHandCursor
                        onPressed: {
                            lookupController.notifyUserDragged();
                            root.startSystemMove();
                        }
                    }
                }

                ToolButton {
                    id: closeBtn
                    implicitWidth: 24
                    implicitHeight: 24
                    text: "×"
                    font.pixelSize: 15
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("隐藏窗口")
                    onClicked: root.hide()
                }
            }

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 1
                color: "#D0D7DE"
            }
        }

        // ── 窗口定位模式切换栏 ───────────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 32
            color: "#F3F5F7"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                spacing: 4

                Repeater {
                    model: [
                        { key: "pinned", label: qsTr("置顶") },
                        { key: "follow_mouse", label: qsTr("跟随") },
                        { key: "dock_left", label: qsTr("左吸附") },
                        { key: "dock_right", label: qsTr("右吸附") }
                    ]

                    delegate: Button {
                        required property var modelData
                        readonly property bool active: lookupController.mode === modelData.key

                        Layout.fillWidth: true
                        Layout.preferredHeight: 24
                        padding: 0
                        text: modelData.label
                        font.pixelSize: 11

                        background: Rectangle {
                            radius: 4
                            color: active ? "#0969DA" : (parent.hovered ? "#E2E6EA" : "transparent")
                            border.color: active ? "#0969DA" : "#D0D7DE"
                            border.width: 1
                        }

                        contentItem: Text {
                            text: parent.text
                            font: parent.font
                            color: active ? "#FFFFFF" : "#24292F"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                        }

                        onClicked: lookupController.setMode(modelData.key)
                    }
                }
            }

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 1
                color: "#E1E4E8"
            }
        }

        // ── Linux Wayland 全局定位降级提示条 ─────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: waylandBannerText.implicitHeight + 10
            visible: !lookupController.globalPositioningSupported
            color: "#FFF8C5"

            Text {
                id: waylandBannerText
                anchors.fill: parent
                anchors.margins: 5
                text: qsTr("当前会话（Wayland）不支持全局坐标定位，请手动拖动窗口。")
                font.pixelSize: 11
                color: "#7D4E00"
                wrapMode: Text.WordWrap
            }

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 1
                color: "#EAD070"
            }
        }

        // ── 轻量手动查词输入框 ───────────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 42
            color: "#FFFFFF"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                spacing: 6

                TextField {
                    id: searchInput
                    Layout.fillWidth: true
                    Layout.preferredHeight: 28
                    font.pixelSize: 12
                    placeholderText: qsTr("输入中英文词汇…")
                    selectByMouse: true
                    verticalAlignment: TextInput.AlignVCenter
                    onAccepted: lookupController.lookupWord(text)
                }

                Button {
                    Layout.preferredHeight: 28
                    text: qsTr("查询")
                    font.pixelSize: 12
                    onClicked: lookupController.lookupWord(searchInput.text)
                }
            }

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 1
                color: "#E1E4E8"
            }
        }

        // ── 内容展示区（状态视图 / 释义列表）─────────────────────────────────
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            // Idle
            Text {
                anchors.centerIn: parent
                width: parent.width - 32
                visible: lookupController.status === "idle"
                text: qsTr("输入词汇或等待外部取词")
                font.pixelSize: 13
                color: "#6E7781"
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }

            // Loading
            Column {
                anchors.centerIn: parent
                spacing: 8
                visible: lookupController.status === "loading"

                BusyIndicator {
                    anchors.horizontalCenter: parent.horizontalCenter
                    running: parent.visible
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: qsTr("正在查询…")
                    font.pixelSize: 12
                    color: "#57606A"
                }
            }

            // NotFound
            Column {
                anchors.centerIn: parent
                width: parent.width - 32
                spacing: 6
                visible: lookupController.status === "not_found"

                Text {
                    width: parent.width
                    text: lookupController.queryText
                    font.pixelSize: 15
                    font.weight: Font.Bold
                    color: "#1F2328"
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                }

                Text {
                    width: parent.width
                    text: qsTr("未找到相关释义")
                    font.pixelSize: 13
                    color: "#6E7781"
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
            }

            // ServiceUnavailable
            Column {
                anchors.centerIn: parent
                width: parent.width - 32
                spacing: 10
                visible: lookupController.status === "service_unavailable"

                Text {
                    width: parent.width
                    text: qsTr("无法连接到本地翻译服务")
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    color: "#CF222E"
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }

                Text {
                    width: parent.width
                    visible: lookupController.errorDetail.length > 0
                    text: lookupController.errorDetail
                    font.pixelSize: 11
                    color: "#6E7781"
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                }

                Button {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: qsTr("重试")
                    onClicked: lookupController.lookupWord(
                                   lookupController.queryText.length > 0
                                       ? lookupController.queryText
                                       : searchInput.text)
                }
            }

            // Error
            Column {
                anchors.centerIn: parent
                width: parent.width - 32
                spacing: 6
                visible: lookupController.status === "error"

                Text {
                    width: parent.width
                    text: qsTr("查询出错")
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    color: "#CF222E"
                    horizontalAlignment: Text.AlignHCenter
                }

                Text {
                    width: parent.width
                    text: lookupController.errorDetail
                    font.pixelSize: 11
                    color: "#57606A"
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                }
            }

            // Found
            ListView {
                id: entriesList
                anchors.fill: parent
                anchors.margins: 10
                spacing: 10
                clip: true
                visible: lookupController.status === "found"
                model: lookupController.entries

                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                }

                header: Column {
                    width: entriesList.width
                    spacing: 4
                    bottomPadding: 8

                    Text {
                        width: parent.width
                        text: lookupController.matchedWord.length > 0
                                  ? lookupController.matchedWord
                                  : lookupController.queryText
                        font.pixelSize: 16
                        font.weight: Font.Bold
                        color: "#1F2328"
                        wrapMode: Text.Wrap
                    }

                    Rectangle {
                        width: parent.width
                        height: 1
                        color: "#EAECEF"
                    }
                }

                delegate: Rectangle {
                    required property var modelData

                    width: entriesList.width
                    implicitHeight: entryCol.implicitHeight + 16
                    radius: 6
                    color: "#FFFFFF"
                    border.color: "#E1E4E8"
                    border.width: 1

                    ColumnLayout {
                        id: entryCol
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6

                            Text {
                                text: modelData.headword || ""
                                font.pixelSize: 13
                                font.weight: Font.DemiBold
                                color: "#1F2328"
                            }

                            Text {
                                visible: (modelData.phonetic || "").length > 0
                                text: "[" + (modelData.phonetic || "") + "]"
                                font.pixelSize: 12
                                color: "#0969DA"
                            }

                            Item { Layout.fillWidth: true }

                            Rectangle {
                                visible: (modelData.dictionary || "").length > 0
                                radius: 3
                                color: "#EFF6FF"
                                border.color: "#BFDBFE"
                                implicitWidth: dictLabel.implicitWidth + 10
                                implicitHeight: dictLabel.implicitHeight + 4

                                Text {
                                    id: dictLabel
                                    anchors.centerIn: parent
                                    text: modelData.dictionary || ""
                                    font.pixelSize: 10
                                    color: "#1D4ED8"
                                }
                            }
                        }

                        TextEdit {
                            Layout.fillWidth: true
                            readOnly: true
                            selectByMouse: true
                            wrapMode: TextEdit.Wrap
                            text: modelData.definition || ""
                            font.pixelSize: 12
                            color: "#24292F"
                        }
                    }
                }
            }
        }
    }

    // ── 四边与右下角拖拽缩放热区 ─────────────────────────────────────────────
    MouseArea {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 5
        cursorShape: Qt.SizeHorCursor
        onPressed: root.startSystemResize(Qt.LeftEdge)
    }
    MouseArea {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 5
        cursorShape: Qt.SizeHorCursor
        onPressed: root.startSystemResize(Qt.RightEdge)
    }
    MouseArea {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 5
        cursorShape: Qt.SizeVerCursor
        onPressed: root.startSystemResize(Qt.BottomEdge)
    }
    MouseArea {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        width: 12
        height: 12
        cursorShape: Qt.SizeFDiagCursor
        onPressed: root.startSystemResize(Qt.RightEdge | Qt.BottomEdge)
    }
}
