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
    color: "#FFFFFF"

    property var navigationSession: null
    property string selectedPath: ""
    property string selectedName: ""

    property int colNameWidth: 280
    property int colTypeWidth: 110
    property int colModifiedWidth: 160
    property int colSizeWidth: 100
    readonly property int colNameMin: 120
    readonly property int colTypeMin: 72
    readonly property int colModifiedMin: 110
    readonly property int colSizeMin: 64
    readonly property int headerHeight: 28
    readonly property int rowHeight: 36
    readonly property int twistWidth: 18
    readonly property int indentUnit: 16
    readonly property int totalColumnsWidth:
        colNameWidth + colTypeWidth + colModifiedWidth + colSizeWidth

    function clearSelection() {
        selectedPath = "";
        selectedName = "";
        filesList.currentIndex = -1;
    }

    readonly property bool canGoBack: navigationSession ? navigationSession.canGoBack : false
    readonly property bool canGoForward: navigationSession ? navigationSession.canGoForward : false

    function changePath(path) {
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

    function clampCol(value, minW) {
        return Math.max(minW, value);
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

    Flickable {
        id: hFlick
        anchors.fill: parent
        anchors.bottomMargin: hFlick.contentWidth > hFlick.width ? 10 : 0
        clip: true
        contentWidth: Math.max(width, filesDetail.totalColumnsWidth)
        contentHeight: height
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.horizontal: ScrollBar {
            policy: hFlick.contentWidth > hFlick.width ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
        }

        Item {
            width: Math.max(hFlick.width, filesDetail.totalColumnsWidth)
            height: hFlick.height

            // 钉住表头
            Rectangle {
                id: headerBar
                anchors.top: parent.top
                anchors.left: parent.left
                width: parent.width
                height: filesDetail.headerHeight
                color: "#F5F5F5"
                z: 2

                Row {
                    id: headerRow
                    anchors.fill: parent
                    anchors.leftMargin: 8

                    Item {
                        width: filesDetail.colNameWidth
                        height: parent.height
                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: filesDetail.twistWidth
                            anchors.verticalCenter: parent.verticalCenter
                            text: qsTr("名称")
                            color: "#333333"
                            font.pixelSize: 12
                            font.bold: true
                        }
                        Rectangle {
                            anchors.right: parent.right
                            width: 1
                            height: parent.height * 0.55
                            anchors.verticalCenter: parent.verticalCenter
                            color: "#C8C8C8"
                        }
                        MouseArea {
                            anchors.right: parent.right
                            anchors.rightMargin: -3
                            width: 6
                            height: parent.height
                            cursorShape: Qt.SplitHCursor
                            property real startX: 0
                            property int startW: 0
                            onPressed: (mouse) => {
                                startX = mapToItem(filesDetail, mouse.x, 0).x;
                                startW = filesDetail.colNameWidth;
                            }
                            onPositionChanged: (mouse) => {
                                if (!pressed)
                                    return;
                                const dx = mapToItem(filesDetail, mouse.x, 0).x - startX;
                                filesDetail.colNameWidth = filesDetail.clampCol(startW + dx, filesDetail.colNameMin);
                            }
                        }
                    }

                    Item {
                        width: filesDetail.colTypeWidth
                        height: parent.height
                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: 8
                            anchors.verticalCenter: parent.verticalCenter
                            text: qsTr("类型")
                            color: "#333333"
                            font.pixelSize: 12
                            font.bold: true
                        }
                        Rectangle {
                            anchors.right: parent.right
                            width: 1
                            height: parent.height * 0.55
                            anchors.verticalCenter: parent.verticalCenter
                            color: "#C8C8C8"
                        }
                        MouseArea {
                            anchors.right: parent.right
                            anchors.rightMargin: -3
                            width: 6
                            height: parent.height
                            cursorShape: Qt.SplitHCursor
                            property real startX: 0
                            property int startW: 0
                            onPressed: (mouse) => {
                                startX = mapToItem(filesDetail, mouse.x, 0).x;
                                startW = filesDetail.colTypeWidth;
                            }
                            onPositionChanged: (mouse) => {
                                if (!pressed)
                                    return;
                                const dx = mapToItem(filesDetail, mouse.x, 0).x - startX;
                                filesDetail.colTypeWidth = filesDetail.clampCol(startW + dx, filesDetail.colTypeMin);
                            }
                        }
                    }

                    Item {
                        width: filesDetail.colModifiedWidth
                        height: parent.height
                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: 8
                            anchors.verticalCenter: parent.verticalCenter
                            text: qsTr("修改时间")
                            color: "#333333"
                            font.pixelSize: 12
                            font.bold: true
                        }
                        Rectangle {
                            anchors.right: parent.right
                            width: 1
                            height: parent.height * 0.55
                            anchors.verticalCenter: parent.verticalCenter
                            color: "#C8C8C8"
                        }
                        MouseArea {
                            anchors.right: parent.right
                            anchors.rightMargin: -3
                            width: 6
                            height: parent.height
                            cursorShape: Qt.SplitHCursor
                            property real startX: 0
                            property int startW: 0
                            onPressed: (mouse) => {
                                startX = mapToItem(filesDetail, mouse.x, 0).x;
                                startW = filesDetail.colModifiedWidth;
                            }
                            onPositionChanged: (mouse) => {
                                if (!pressed)
                                    return;
                                const dx = mapToItem(filesDetail, mouse.x, 0).x - startX;
                                filesDetail.colModifiedWidth = filesDetail.clampCol(startW + dx, filesDetail.colModifiedMin);
                            }
                        }
                    }

                    Item {
                        width: filesDetail.colSizeWidth
                        height: parent.height
                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: 8
                            anchors.verticalCenter: parent.verticalCenter
                            text: qsTr("大小")
                            color: "#333333"
                            font.pixelSize: 12
                            font.bold: true
                        }
                    }
                }

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    height: 1
                    color: "#D0D0D0"
                }
            }

            ListView {
                id: filesList
                anchors.top: headerBar.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                model: fileModel
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                flickableDirection: Flickable.VerticalFlick
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                delegate: Item {
                    id: rowRoot
                    width: filesList.width
                    height: filesDetail.rowHeight
                    required property int index
                    required property string name
                    required property string path
                    required property bool isDir
                    required property int depth
                    required property bool expanded
                    required property string typeText
                    required property string modifiedText
                    required property string sizeText

                    Rectangle {
                        id: rowBg
                        anchors.fill: parent
                        color: filesList.currentIndex === rowRoot.index ? "#E3F2FD" : "#FFFFFF"

                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: 8

                            // 名称列（含缩进 + 三角）
                            Item {
                                width: filesDetail.colNameWidth
                                height: parent.height

                                Item {
                                    id: indentSpacer
                                    anchors.left: parent.left
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: rowRoot.depth * filesDetail.indentUnit
                                    height: 1
                                }

                                Item {
                                    id: twistArea
                                    anchors.left: indentSpacer.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: filesDetail.twistWidth
                                    height: filesDetail.twistWidth

                                    // 自绘三角：收起朝右 / 展开朝下
                                    Canvas {
                                        id: twistCanvas
                                        anchors.centerIn: parent
                                        width: 10
                                        height: 10
                                        visible: rowRoot.isDir
                                        onPaint: {
                                            var ctx = getContext("2d");
                                            ctx.clearRect(0, 0, width, height);
                                            ctx.fillStyle = "#555555";
                                            ctx.beginPath();
                                            if (rowRoot.expanded) {
                                                ctx.moveTo(1, 2);
                                                ctx.lineTo(9, 2);
                                                ctx.lineTo(5, 8);
                                            } else {
                                                ctx.moveTo(2, 1);
                                                ctx.lineTo(8, 5);
                                                ctx.lineTo(2, 9);
                                            }
                                            ctx.closePath();
                                            ctx.fill();
                                        }
                                        Connections {
                                            target: rowRoot
                                            function onExpandedChanged() { twistCanvas.requestPaint(); }
                                        }
                                        Component.onCompleted: requestPaint()
                                    }

                                }

                                Text {
                                    id: nameLabel
                                    anchors.left: twistArea.right
                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.leftMargin: 4
                                    anchors.rightMargin: 8
                                    elide: Text.ElideRight
                                    text: rowRoot.name
                                    color: "#222222"
                                    font.pixelSize: 13

                                    HoverHandler {
                                        acceptedDevices: PointerDevice.Mouse
                                        onPointChanged: {
                                            if (typeof hoverLookupClient === "undefined"
                                                    || !hoverLookupClient || !hoverLookupClient.enabled)
                                                return;
                                            const name = rowRoot.name || "";
                                            const cw = nameLabel.contentWidth;
                                            if (name.length === 0 || cw <= 0 || point.position.x > cw) {
                                                hoverLookupClient.cancelHover();
                                                return;
                                            }
                                            const ratio = Math.max(0, Math.min(1, point.position.x / cw));
                                            const offset = Math.min(
                                                        name.length - 1, Math.floor(ratio * name.length));
                                            const gp = nameLabel.mapToGlobal(
                                                        point.position.x, point.position.y);
                                            hoverLookupClient.reportHover(
                                                        name, offset, Math.round(gp.x), Math.round(gp.y),
                                                        "file_list");
                                        }
                                        onHoveredChanged: {
                                            if (!hovered && typeof hoverLookupClient !== "undefined"
                                                    && hoverLookupClient) {
                                                hoverLookupClient.cancelHover();
                                            }
                                        }
                                    }
                                }
                            }

                            Text {
                                width: filesDetail.colTypeWidth
                                height: parent.height
                                verticalAlignment: Text.AlignVCenter
                                leftPadding: 8
                                rightPadding: 8
                                elide: Text.ElideRight
                                text: rowRoot.typeText
                                color: "#444444"
                                font.pixelSize: 12
                            }

                            Text {
                                width: filesDetail.colModifiedWidth
                                height: parent.height
                                verticalAlignment: Text.AlignVCenter
                                leftPadding: 8
                                rightPadding: 8
                                elide: Text.ElideRight
                                text: rowRoot.modifiedText
                                color: "#444444"
                                font.pixelSize: 12
                            }

                            Text {
                                width: filesDetail.colSizeWidth
                                height: parent.height
                                verticalAlignment: Text.AlignVCenter
                                leftPadding: 8
                                rightPadding: 8
                                elide: Text.ElideRight
                                text: rowRoot.sizeText
                                color: "#444444"
                                font.pixelSize: 12
                            }
                        }

                        MouseArea {
                            id: rowMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            z: 0
                            onEntered: {
                                if (filesList.currentIndex !== rowRoot.index)
                                    rowBg.color = "#F0F0F0";
                            }
                            onExited: {
                                rowBg.color = (filesList.currentIndex === rowRoot.index) ? "#E3F2FD" : "#FFFFFF";
                            }
                            onClicked: (mouse) => {
                                const twistLeft = 8 + rowRoot.depth * filesDetail.indentUnit;
                                if (rowRoot.isDir && mouse.x >= twistLeft
                                        && mouse.x < twistLeft + filesDetail.twistWidth) {
                                    fileModel.toggleExpanded(rowRoot.index);
                                    return;
                                }
                                filesList.currentIndex = rowRoot.index;
                                filesDetail.selectedPath = rowRoot.path;
                                filesDetail.selectedName = rowRoot.name;
                                rowBg.color = "#E3F2FD";
                            }
                            onDoubleClicked: {
                                if (!navigationSession)
                                    return;
                                navigationSession.submitAddress(rowRoot.path);
                            }
                        }
                    }
                }
            }
        }
    }

    Component.onCompleted: {
        if (navigationSession && navigationSession.currentPath.length > 0)
            fileModel.parentPath = navigationSession.currentPath;
    }
}
