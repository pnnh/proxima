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

    // 由 FilesPage 注入统一导航会话
    property var navigationSession: null
    property string selectedPath: ""
    property string selectedName: ""

    function clearSelection() {
        selectedPath = "";
        selectedName = "";
        filesList.currentIndex = -1;
    }


    readonly property bool canGoBack: navigationSession ? navigationSession.canGoBack : false
    readonly property bool canGoForward: navigationSession ? navigationSession.canGoForward : false

    function changePath(path) {
        // 仅活动标签会话（由 FilesPage 注入）
        if (!navigationSession)
            return;
        navigationSession.resetTo(path);
    }

    function goBack() {
        if (navigationSession)
            navigationSession.goBack();
    }

    function goForward() {
        if (navigationSession)
            navigationSession.goForward();
    }

    function reload() {
        if (navigationSession)
            navigationSession.reload();
    }

    FileViewModel {
        id: fileModel
    }

    Connections {
        target: navigationSession
        function onCurrentPathChanged() {
            if (navigationSession)
                fileModel.parentPath = navigationSession.currentPath;
            filesDetail.clearSelection();
        }
        function onReloadRequested() {
            fileModel.reload();
        }
    }

    Connections {
        target: fileModel
        function onLastErrorChanged() {
            if (!navigationSession)
                return;
            if (fileModel.lastError.length > 0)
                navigationSession.reportError(fileModel.lastError);
        }
    }

    ListView {
        id: filesList
        anchors.fill: parent
        model: fileModel
        anchors.rightMargin: 1
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        delegate: Item {
            width: filesList.width
            height: 40
            Rectangle {
                color: filesList.currentIndex === index ? "#E3F2FD" : "#FFFFFF"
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
                        parent.color = (filesList.currentIndex === index) ? "#E3F2FD" : "#FFFFFF";
                    }
                    onClicked: {
                        filesList.currentIndex = index;
                        filesDetail.selectedPath = model.path;
                        filesDetail.selectedName = model.name;
                    }
                    onDoubleClicked: {
                        if (!navigationSession)
                            return;
                        navigationSession.submitAddress(model.path);
                    }
                }
            }
        }
    }

    Component.onCompleted: {
        if (navigationSession && navigationSession.currentPath.length > 0)
            fileModel.parentPath = navigationSession.currentPath;
        filesPage.pathChanged.connect(filesDetail.changePath);
    }
}
