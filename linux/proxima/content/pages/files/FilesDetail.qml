import QtQuick 2.15
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import quick 1.0

Rectangle {
    id: filesDetail
    width: parent.width
    anchors.right: parent.right
    anchors.top: parent.top
    anchors.bottom: parent.bottom
    height: parent.height

    property var pathHistory: []
    property bool canGoBack: false

    function changePath(path: string) {
        // Called from the left nav — reset history and jump to the chosen root
        console.log('changePath2', path);
        pathHistory = [];
        canGoBack = false;
        filesList.model.parentPath = path;
    }

    function goBack() {
        if (pathHistory.length > 0) {
            let prev = pathHistory[pathHistory.length - 1];
            pathHistory = pathHistory.slice(0, pathHistory.length - 1);
            canGoBack = pathHistory.length > 0;
            filesList.model.parentPath = prev;
        }
    }

    ListView {
        id: filesList
        anchors.fill: parent
        model: FileViewModel {}
        anchors.rightMargin: 1
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        delegate: Item {
            width: filesList.width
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
                    onDoubleClicked: {
                        console.log("double clicked", model.path);
                        // Push current path to history before navigating deeper
                        filesDetail.pathHistory.push(filesList.model.parentPath);
                        filesDetail.pathHistory = filesDetail.pathHistory;
                        filesDetail.canGoBack = true;
                        filesList.model.parentPath = model.path;
                    }
                }
            }
        }
    }

    Component.onCompleted: () => {
        console.log("xxx");
        filesPage.pathChanged.connect(filesDetail.changePath);
    }
}
