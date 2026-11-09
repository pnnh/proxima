import QtQuick 2.15
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import quick 1.0
import QtQuick.Dialogs

Rectangle {
    id: filesPage
    color: "#FFFFFF"
    anchors.left: parent.left
    anchors.right: parent.right
    anchors.bottom: parent.bottom
    height: parent.height

    signal pathChanged(string name)

    property int topNavHeight: 40
    property bool addressEditing: false
    property string addressDraft: ""

    NavigationSession {
        id: navSession
    }

    function beginAddressEdit() {
        addressDraft = navSession.currentPath;
        addressEditing = true;
        addressField.forceActiveFocus();
        addressField.selectAll();
    }

    function cancelAddressEdit() {
        addressEditing = false;
        addressDraft = navSession.currentPath;
    }

    function submitAddressEdit() {
        const ok = navSession.submitAddress(addressDraft);
        if (ok) {
            addressEditing = false;
            addressDraft = navSession.currentPath;
        }
        // 失败时保持编辑态，错误条显示 lastError
    }

    Connections {
        target: navSession
        function onCurrentPathChanged() {
            if (addressEditing) {
                // 外部导航变化：丢弃草稿（FR-014）
                addressEditing = false;
            }
            addressDraft = navSession.currentPath;
        }
    }

    FolderDialog {
        id: fileDialog
        title: "选择文件"
        onAccepted: {
            console.log("你选择的文件: " + selectedFolder);
            let newPathModel = {
                path: selectedFolder
            };
            locationListModel.appendDirectory(newPathModel);
        }
        onRejected: {
            console.log("用户取消了选择");
        }
    }

    Rectangle {
        id: topToolbar
        color: "#E0E0E0"
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: topNavHeight

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            spacing: 4

            Rectangle {
                id: topNav
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                color: addNavArea.containsMouse ? "#D0D0D0" : "transparent"
                radius: 4

                Image {
                    anchors.centerIn: parent
                    width: 20
                    height: 20
                    source: "qrc:/qt/qml/quick/content/assets/icons/files/add.svg"
                }

                MouseArea {
                    id: addNavArea
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: fileDialog.open()
                }
            }

            Rectangle {
                id: backButton
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                color: backNavArea.containsMouse && navSession.canGoBack ? "#D0D0D0" : "transparent"
                radius: 4
                opacity: navSession.canGoBack ? 1.0 : 0.3

                Text {
                    anchors.centerIn: parent
                    text: "\u2039"
                    font.pixelSize: 22
                    font.bold: true
                    color: "#333333"
                }

                MouseArea {
                    id: backNavArea
                    anchors.fill: parent
                    hoverEnabled: true
                    enabled: navSession.canGoBack
                    onClicked: navSession.goBack()
                }
            }

            Rectangle {
                id: forwardButton
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                color: forwardNavArea.containsMouse && navSession.canGoForward ? "#D0D0D0" : "transparent"
                radius: 4
                opacity: navSession.canGoForward ? 1.0 : 0.3

                Text {
                    anchors.centerIn: parent
                    text: "\u203A"
                    font.pixelSize: 22
                    font.bold: true
                    color: "#333333"
                }

                MouseArea {
                    id: forwardNavArea
                    anchors.fill: parent
                    hoverEnabled: true
                    enabled: navSession.canGoForward
                    onClicked: navSession.goForward()
                }
            }

            Rectangle {
                id: refreshButton
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                color: refreshNavArea.containsMouse ? "#D0D0D0" : "transparent"
                radius: 4
                opacity: navSession.currentPath.length > 0 ? 1.0 : 0.3

                Text {
                    anchors.centerIn: parent
                    text: "\u21BB"
                    font.pixelSize: 16
                    color: "#333333"
                }

                MouseArea {
                    id: refreshNavArea
                    anchors.fill: parent
                    hoverEnabled: true
                    enabled: navSession.currentPath.length > 0
                    onClicked: navSession.reload()
                }
            }

            // 地址栏：非编辑显示路径；编辑态 TextField
            Rectangle {
                id: addressBar
                Layout.fillWidth: true
                Layout.preferredHeight: 28
                Layout.alignment: Qt.AlignVCenter
                color: "#FFFFFF"
                border.color: "#B0B0B0"
                border.width: 1
                radius: 4

                Text {
                    id: addressLabel
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideMiddle
                    color: "#222222"
                    text: navSession.currentPath
                    visible: !addressEditing
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: !addressEditing
                    onClicked: beginAddressEdit()
                }

                TextField {
                    id: addressField
                    anchors.fill: parent
                    anchors.margins: 1
                    visible: addressEditing
                    text: addressDraft
                    selectByMouse: true
                    onTextChanged: addressDraft = text
                    Keys.onEscapePressed: cancelAddressEdit()
                    onAccepted: submitAddressEdit()
                }
            }
        }
    }

    // 错误提示条
    Rectangle {
        id: errorBar
        visible: navSession.lastError.length > 0
        color: "#FFF3CD"
        anchors.top: topToolbar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: visible ? 28 : 0

        Text {
            anchors.fill: parent
            anchors.leftMargin: 12
            verticalAlignment: Text.AlignVCenter
            color: "#856404"
            text: navSession.lastError
            elide: Text.ElideRight
        }
    }

    Rectangle {
        id: leftNavView
        color: "#FFFFFF"
        anchors.left: parent.left
        anchors.top: errorBar.visible ? errorBar.bottom : topToolbar.bottom
        anchors.bottom: parent.bottom
        width: 200

        LocationViewModel {
            id: locationListModel
            files: false
        }

        ListView {
            id: filesList
            anchors.top: parent.top
            width: parent.width
            height: parent.height
            model: locationListModel
            anchors.rightMargin: 1
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            delegate: Item {
                width: parent.width
                height: 40
                Rectangle {
                    color: "#FFFFFF"
                    anchors.fill: parent

                    Text {
                        anchors.left: parent.left
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.margins: 16
                        width: parent.width
                        clip: true
                        text: model.name
                    }
                    MouseArea {
                        hoverEnabled: true
                        anchors.fill: parent
                        onEntered: {
                            parent.color = "#F0F0F0";
                        }
                        onExited: {
                            parent.color = "#FFFFFF";
                        }
                        onClicked: {
                            filesPage.pathChanged(model.path);
                        }
                    }
                }
            }
        }

        Rectangle {
            color: "#E0E0E0"
            anchors.top: parent.top
            anchors.right: parent.right
            width: 1
            height: parent.height
        }
    }

    Loader {
        id: myLoader
        anchors.top: errorBar.visible ? errorBar.bottom : topToolbar.bottom
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        width: parent.width - leftNavView.width
        sourceComponent: detailComponent
        onLoaded: {
            if (item)
                item.navigationSession = navSession;
        }
    }
    Component {
        id: detailComponent
        FilesDetail {}
    }
    Component {
        id: emptyComponent

        Text {
            anchors.centerIn: parent
            text: "暂无内容"
        }
    }
}
