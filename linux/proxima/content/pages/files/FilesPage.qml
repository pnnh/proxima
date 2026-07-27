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

        Row {
            anchors.left: parent.left
            anchors.leftMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4

            Rectangle {
                id: topNav
                width: 32
                height: 32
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
                width: 32
                height: 32
                color: backNavArea.containsMouse && myLoader.item && myLoader.item.canGoBack ? "#D0D0D0" : "transparent"
                radius: 4
                opacity: myLoader.item && myLoader.item.canGoBack ? 1.0 : 0.3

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
                    enabled: myLoader.item && myLoader.item.canGoBack
                    onClicked: {
                        if (myLoader.item)
                            myLoader.item.goBack();
                    }
                }
            }
        }
    }

    Rectangle {
        id: leftNavView
        color: "#FFFFFF"
        anchors.left: parent.left
        anchors.top: topToolbar.bottom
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
                            console.log('click');
                            filesPage.pathChanged(model.path);
                        }
                    }
                }
            }
        }

        // Rendered last so it always paints above ListView delegates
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
        anchors.top: topToolbar.bottom
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        width: parent.width - leftNavView.width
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
    Component.onCompleted: () => {
        myLoader.sourceComponent = detailComponent;
    }
}
