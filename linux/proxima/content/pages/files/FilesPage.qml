import QtQuick 2.15
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import quick 1.0

Rectangle {
    id: filesPage
    color: "#FFFFFF"
    anchors.left: parent.left
    anchors.right: parent.right
    anchors.bottom: parent.bottom
    height: parent.height

    signal pathChanged(string name)
    signal openSettingsRequested()

    property int tabBarHeight: 32
    property int topNavHeight: 40
    property int sidebarWidth: 200
    property bool sidebarVisible: false
    property bool addressEditing: false
    property string addressDraft: ""
    property bool currentStarred: false

    property int nextTabId: 1
    property var tabs: []
    property int activeIndex: 0
    property bool webEnabled: (typeof proximaWebEngineEnabled !== "undefined")
                              ? proximaWebEngineEnabled : false
    property bool pdfEnabled: (typeof proximaPdfEnabled !== "undefined")
                              ? proximaPdfEnabled : false

    readonly property var activeTab: (tabs.length > 0 && activeIndex >= 0 && activeIndex < tabs.length)
                                     ? tabs[activeIndex] : null
    readonly property var activeSession: activeTab ? activeTab.session : null
    readonly property bool canCloseTab: tabs.length > 1
    readonly property bool showingWeb: !!(activeSession && activeSession.contentKind === "web" && webEnabled)
    readonly property string activeLocalMode: (activeSession && activeSession.contentKind === "file")
                                              ? activeSession.localMode : "directory"
    readonly property string commandBarProfile: {
        if (!activeSession)
            return "none";
        if (showingWeb)
            return "web";
        if (activeSession.contentKind !== "file")
            return "none";
        const m = activeSession.localMode;
        if (m === "directory" || m === "textPreview" || m === "imagePreview" || m === "fileInfo")
            return m;
        if (m === "pdfPreview" && pdfEnabled)
            return m;
        return "none";
    }

    Component {
        id: sessionComponent
        NavigationSession {}
    }

    function titleFromPath(path) {
        if (!path || path.length === 0)
            return qsTr("新标签");
        const lower = path.toLowerCase();
        if (lower.startsWith("http://") || lower.startsWith("https://")) {
            // 网页标题：主机名或截断 URL
            try {
                const withoutScheme = path.replace(/^https?:\/\//i, "");
                const host = withoutScheme.split("/")[0];
                return host.length > 0 ? host : path.substring(0, 24);
            } catch (e) {
                return path.substring(0, 24);
            }
        }
        let p = path;
        while (p.length > 1 && (p.endsWith("/") || p.endsWith("\\")))
            p = p.substring(0, p.length - 1);
        const idx = Math.max(p.lastIndexOf("/"), p.lastIndexOf("\\"));
        if (idx < 0)
            return p;
        if (idx === 0 && p.length === 1)
            return "/";
        const name = p.substring(idx + 1);
        return name.length > 0 ? name : "/";
    }

    function refreshTabTitleAt(index) {
        if (index < 0 || index >= tabs.length)
            return;
        const t = tabs[index];
        const newTitle = titleFromPath(t.session.currentPath);
        if (t.title === newTitle)
            return;
        let copy = tabs.slice();
        copy[index] = {
            id: t.id,
            title: newTitle,
            session: t.session
        };
        tabs = copy;
    }

    function bindSessionTitle(session) {
        session.currentPathChanged.connect(function () {
            for (let i = 0; i < tabs.length; ++i) {
                if (tabs[i].session === session) {
                    refreshTabTitleAt(i);
                    break;
                }
            }
            if (activeSession === session) {
                if (addressEditing)
                    addressEditing = false;
                addressDraft = session.currentPath;
                // 路径变化时也要切换目录/预览内容区（不仅依赖 localModeChanged）
                syncActiveToUi();
                refreshStarState();
            }
        });
    }

    function createTab(activate) {
        const session = sessionComponent.createObject(filesPage);
        session.webBrowsingEnabled = webEnabled;
        const id = nextTabId++;
        bindSessionTitle(session);
        session.contentKindChanged.connect(function () {
            if (activeSession === session)
                syncActiveToUi();
        });
        session.localModeChanged.connect(function () {
            if (activeSession === session)
                syncActiveToUi();
        });
        const tab = {
            id: id,
            title: titleFromPath(session.currentPath),
            session: session
        };
        let copy = tabs.slice();
        copy.push(tab);
        tabs = copy;
        if (activate) {
            addressEditing = false;
            activeIndex = tabs.length - 1;
            syncActiveToUi();
        }
        return tab;
    }

    function activateTab(index) {
        if (index < 0 || index >= tabs.length || index === activeIndex)
            return;
        addressEditing = false;
        activeIndex = index;
        syncActiveToUi();
        refreshStarState();
    }

    function closeTab(index) {
        if (!canCloseTab)
            return;
        if (index < 0 || index >= tabs.length)
            return;

        const removing = tabs[index];
        let copy = tabs.slice();
        copy.splice(index, 1);
        tabs = copy;

        // 先右后左
        let newActive = activeIndex;
        if (index < activeIndex) {
            newActive = activeIndex - 1;
        } else if (index === activeIndex) {
            if (index < tabs.length)
                newActive = index; // 原右侧顶上
            else
                newActive = tabs.length - 1; // 左侧
        }
        addressEditing = false;
        activeIndex = Math.max(0, Math.min(newActive, tabs.length - 1));
        removing.session.destroy();
        syncActiveToUi();
    }

    function applyLoaderComponent(comp) {
        myLoader.source = "";
        myLoader.sourceComponent = comp;
        if (myLoader.status === Loader.Ready && myLoader.item
                && myLoader.item.navigationSession !== undefined) {
            myLoader.item.navigationSession = activeSession;
        }
    }

    function syncActiveToUi() {
        if (!activeSession)
            return;
        addressDraft = activeSession.currentPath;
        if (showingWeb) {
            myLoader.setSource("WebPane.qml", { "navigationSession": activeSession });
            return;
        }
        const mode = activeSession.localMode;
        if (mode === "textPreview") {
            applyLoaderComponent(textPreviewComponent);
        } else if (mode === "imagePreview") {
            applyLoaderComponent(imagePreviewComponent);
        } else if (mode === "pdfPreview" && pdfEnabled) {
            myLoader.setSource("qrc:/qt/qml/MTPdf/PdfPreviewPane.qml", { "navigationSession": activeSession });
        } else if (mode === "fileInfo") {
            applyLoaderComponent(fileInfoComponent);
        } else {
            applyLoaderComponent(detailComponent);
        }
    }

    function openLocalTarget(urlOrPath) {
        if (!activeSession || !urlOrPath)
            return;
        const path = urlOrPath.toString();
        const ok = activeSession.submitAddress(path);
        if (ok) {
            addressEditing = false;
            addressDraft = activeSession.currentPath;
            refreshTabTitleAt(activeIndex);
            syncActiveToUi();
        }
    }

    function pickAndOpenLocalTarget() {
        const path = openTargetPicker.pick();
        if (path && path.length > 0)
            openLocalTarget(path);
    }

    function bookmarkKindForSession(session) {
        if (!session)
            return "file";
        if (session.contentKind === "web")
            return "web";
        if (session.localMode === "directory")
            return "directory";
        return "file";
    }

    function refreshStarState() {
        if (!activeSession || !bookmarkListModel)
            currentStarred = false;
        else
            currentStarred = bookmarkListModel.isStarred(activeSession.currentPath);
    }

    function toggleCurrentBookmark() {
        if (!activeSession || !activeSession.currentPath
                || activeSession.currentPath.length === 0)
            return;
        bookmarkListModel.toggleBookmark(activeSession.currentPath,
                                         bookmarkKindForSession(activeSession));
        refreshStarState();
        if (!sidebarVisible)
            sidebarVisible = true;
    }

    function faviconForBookmark(url, kind) {
        if (kind !== "web")
            return "";
        try {
            const m = String(url).match(/^https?:\/\/([^\/?#]+)/i);
            if (!m || !m[1])
                return "";
            return "https://www.google.com/s2/favicons?domain=" + m[1] + "&sz=32";
        } catch (e) {
            return "";
        }
    }

    function openBookmarkInCurrentTab(url) {
        if (!activeSession || !url)
            return;
        activeSession.submitAddress(url);
        refreshStarState();
    }

    function openBookmarkInNewTab(url) {
        if (!url)
            return;
        const tab = createTab(true);
        if (!tab || !tab.session)
            return;
        tab.session.submitAddress(url);
        refreshTabTitleAt(activeIndex);
        syncActiveToUi();
        refreshStarState();
    }

    property string bookmarkMenuUrl: ""

    Menu {
        id: bookmarkContextMenu
        MenuItem {
            text: qsTr("打开")
            onTriggered: openBookmarkInCurrentTab(filesPage.bookmarkMenuUrl)
        }
        MenuItem {
            text: qsTr("在新标签打开")
            onTriggered: openBookmarkInNewTab(filesPage.bookmarkMenuUrl)
        }
        MenuSeparator {}
        MenuItem {
            text: qsTr("取消收藏")
            onTriggered: {
                bookmarkListModel.removeBookmark(filesPage.bookmarkMenuUrl);
                refreshStarState();
            }
        }
    }

    function beginAddressEdit() {
        if (!activeSession)
            return;
        addressDraft = activeSession.currentPath;
        addressEditing = true;
        addressField.forceActiveFocus();
        addressField.selectAll();
    }

    function cancelAddressEdit() {
        addressEditing = false;
        addressDraft = activeSession ? activeSession.currentPath : "";
    }

    function submitAddressEdit() {
        if (!activeSession)
            return;
        const ok = activeSession.submitAddress(addressDraft);
        if (ok) {
            addressEditing = false;
            addressDraft = activeSession.currentPath;
            refreshTabTitleAt(activeIndex);
            syncActiveToUi();
        }
    }

    OpenTargetPicker {
        id: openTargetPicker
    }

    // 应用级展开钮：相对窗口左上固定，不随主 chrome 右移
    Rectangle {
        id: sidebarToggle
        z: 1000
        anchors.left: parent.left
        anchors.leftMargin: 4
        anchors.top: parent.top
        anchors.topMargin: Math.round((tabBarHeight - 26) / 2)
        width: 26
        height: 26
        radius: 4
        color: sidebarToggleArea.containsMouse || filesPage.sidebarVisible
               ? "#E0E0E0" : "transparent"

        Item {
            anchors.centerIn: parent
            width: 14
            height: 12
            Rectangle {
                width: 2
                height: parent.height
                color: "#333333"
                radius: 1
            }
            Rectangle {
                x: 4
                y: 1
                width: 10
                height: 2
                color: "#333333"
                radius: 1
            }
            Rectangle {
                x: 4
                y: 5
                width: 10
                height: 2
                color: "#333333"
                radius: 1
            }
            Rectangle {
                x: 4
                y: 9
                width: 10
                height: 2
                color: "#333333"
                radius: 1
            }
        }

        MouseArea {
            id: sidebarToggleArea
            anchors.fill: parent
            hoverEnabled: true
            onClicked: filesPage.sidebarVisible = !filesPage.sidebarVisible
        }
    }

    // 标签栏（左缘贴主侧栏右缘）
    Rectangle {
        id: tabBar
        color: "#F3F3F3"
        anchors.top: parent.top
        anchors.left: leftNavView.right
        anchors.right: parent.right
        height: tabBarHeight

        Row {
            id: tabRow
            // 侧栏收起时避让固定展开钮；展开后钮在侧栏内，标签行可靠左
            anchors.left: parent.left
            anchors.leftMargin: filesPage.sidebarVisible ? 4 : 34
            anchors.right: settingsBtn.left
            anchors.rightMargin: 4
            anchors.verticalCenter: parent.verticalCenter
            clip: true
            spacing: 2

            Repeater {
                model: tabs.length
                delegate: Rectangle {
                    required property int index
                    width: 140
                    height: 26
                    radius: 4
                    color: index === filesPage.activeIndex ? "#FFFFFF" : (tabHover.containsMouse ? "#E8E8E8" : "transparent")
                    border.color: index === filesPage.activeIndex ? "#C0C0C0" : "transparent"
                    border.width: 1

                    Text {
                        id: tabTitle
                        anchors.left: parent.left
                        anchors.right: closeBtn.left
                        anchors.leftMargin: 8
                        anchors.rightMargin: 2
                        anchors.verticalCenter: parent.verticalCenter
                        elide: Text.ElideRight
                        text: filesPage.tabs[index] ? filesPage.tabs[index].title : ""
                        color: "#222222"
                        font.pixelSize: 12
                    }

                    Text {
                        id: closeBtn
                        visible: filesPage.canCloseTab
                        anchors.right: parent.right
                        anchors.rightMargin: 6
                        anchors.verticalCenter: parent.verticalCenter
                        text: "×"
                        color: closeHover.containsMouse ? "#000000" : "#666666"
                        font.pixelSize: 14
                        width: visible ? 14 : 0
                        MouseArea {
                            id: closeHover
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: {
                                mouse.accepted = true;
                                filesPage.closeTab(index);
                            }
                        }
                    }

                    MouseArea {
                        id: tabHover
                        anchors.fill: parent
                        hoverEnabled: true
                        z: -1
                        onClicked: filesPage.activateTab(index)
                    }
                }
            }

            Rectangle {
                width: 26
                height: 26
                radius: 4
                color: addTabHover.containsMouse ? "#E0E0E0" : "transparent"
                Text {
                    anchors.centerIn: parent
                    text: "+"
                    font.pixelSize: 16
                    color: "#333333"
                }
                MouseArea {
                    id: addTabHover
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: filesPage.createTab(true)
                }
            }
        }

        // 最右侧齿轮设置入口
        Rectangle {
            id: settingsBtn
            anchors.right: parent.right
            anchors.rightMargin: 4
            anchors.verticalCenter: parent.verticalCenter
            width: 26
            height: 26
            radius: 4
            color: settingsBtnArea.containsMouse ? "#E0E0E0" : "transparent"

            Text {
                anchors.centerIn: parent
                text: "\u2699"
                font.pixelSize: 15
                color: "#333333"
            }

            ToolTip.visible: settingsBtnArea.containsMouse
            ToolTip.text: qsTr("设置")

            MouseArea {
                id: settingsBtnArea
                anchors.fill: parent
                hoverEnabled: true
                onClicked: filesPage.openSettingsRequested()
            }
        }
    }

    Rectangle {
        id: topToolbar
        color: "#E0E0E0"
        anchors.top: tabBar.bottom
        anchors.left: leftNavView.right
        anchors.right: parent.right
        height: topNavHeight

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            spacing: 4

            Rectangle {
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                color: backNavArea.containsMouse && activeSession && activeSession.canGoBack ? "#D0D0D0" : "transparent"
                radius: 4
                opacity: activeSession && activeSession.canGoBack ? 1.0 : 0.3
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
                    enabled: activeSession && activeSession.canGoBack
                    onClicked: activeSession.goBack()
                }
            }

            Rectangle {
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                color: forwardNavArea.containsMouse && activeSession && activeSession.canGoForward ? "#D0D0D0" : "transparent"
                radius: 4
                opacity: activeSession && activeSession.canGoForward ? 1.0 : 0.3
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
                    enabled: activeSession && activeSession.canGoForward
                    onClicked: activeSession.goForward()
                }
            }

            Rectangle {
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                color: refreshNavArea.containsMouse ? "#D0D0D0" : "transparent"
                radius: 4
                opacity: activeSession && activeSession.currentPath.length > 0 ? 1.0 : 0.3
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
                    enabled: activeSession && activeSession.currentPath.length > 0
                    onClicked: activeSession.reload()
                }
            }

            Rectangle {
                id: addressBar
                Layout.fillWidth: true
                Layout.preferredHeight: 28
                Layout.alignment: Qt.AlignVCenter
                color: "#FFFFFF"
                border.color: "#B0B0B0"
                border.width: 1
                radius: 4

                // 地址栏最左侧：打开本地目标（系统单选文件或目录）
                Rectangle {
                    id: openTargetBtn
                    anchors.left: parent.left
                    anchors.leftMargin: 2
                    anchors.verticalCenter: parent.verticalCenter
                    width: 24
                    height: 24
                    radius: 3
                    color: openTargetHover.containsMouse ? "#E8E8E8" : "transparent"
                    // 矢量文件夹图标（不依赖 qrc，避免资源未入包时灰块）
                    Canvas {
                        id: folderIcon
                        anchors.centerIn: parent
                        width: 16
                        height: 14
                        onPaint: {
                            var ctx = getContext("2d");
                            ctx.clearRect(0, 0, width, height);
                            ctx.fillStyle = "#333333";
                            ctx.beginPath();
                            ctx.moveTo(1, 3);
                            ctx.lineTo(1, 2);
                            ctx.lineTo(6, 2);
                            ctx.lineTo(7.5, 3.5);
                            ctx.lineTo(15, 3.5);
                            ctx.lineTo(15, 13);
                            ctx.lineTo(1, 13);
                            ctx.closePath();
                            ctx.fill();
                            ctx.fillStyle = "#555555";
                            ctx.fillRect(1, 5.5, 14, 7.5);
                        }
                        Component.onCompleted: requestPaint()
                    }
                    MouseArea {
                        id: openTargetHover
                        anchors.fill: parent
                        hoverEnabled: true
                        enabled: !!activeSession
                        onClicked: pickAndOpenLocalTarget()
                    }
                }

                Text {
                    anchors.left: openTargetBtn.right
                    anchors.right: starBtn.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    anchors.leftMargin: 4
                    anchors.rightMargin: 4
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideMiddle
                    color: "#222222"
                    text: activeSession ? activeSession.currentPath : ""
                    visible: !addressEditing
                }

                MouseArea {
                    anchors.left: openTargetBtn.right
                    anchors.right: starBtn.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    enabled: !addressEditing && !!activeSession
                    onClicked: beginAddressEdit()
                }

                TextField {
                    id: addressField
                    anchors.left: openTargetBtn.right
                    anchors.right: starBtn.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    anchors.margins: 1
                    visible: addressEditing
                    text: addressDraft
                    selectByMouse: true
                    onTextChanged: addressDraft = text
                    Keys.onEscapePressed: cancelAddressEdit()
                    onAccepted: submitAddressEdit()
                }

                // 地址栏最右侧：收藏 / 取消收藏
                Rectangle {
                    id: starBtn
                    anchors.right: parent.right
                    anchors.rightMargin: 2
                    anchors.verticalCenter: parent.verticalCenter
                    width: 24
                    height: 24
                    radius: 3
                    color: starHover.containsMouse ? "#E8E8E8" : "transparent"
                    opacity: activeSession && activeSession.currentPath.length > 0 ? 1.0 : 0.35
                    Image {
                        anchors.centerIn: parent
                        width: 16
                        height: 16
                        source: "qrc:/qt/qml/quick/content/assets/icons/files/star.svg"
                        opacity: filesPage.currentStarred ? 1.0 : 0.35
                    }
                    MouseArea {
                        id: starHover
                        anchors.fill: parent
                        hoverEnabled: true
                        enabled: !!activeSession && activeSession.currentPath.length > 0
                        onClicked: toggleCurrentBookmark()
                    }
                }
            }
        }
    }

    FileOps {
        id: fileOps
    }

    Dialog {
        id: nameInputDialog
        property string mode: "folder" // folder | text | rename
        property string renamePath: ""
        title: mode === "rename" ? qsTr("重命名") : (mode === "text" ? qsTr("新建文本文件") : qsTr("新建文件夹"))
        modal: true
        focus: true
        // 根是 Window 而非 ApplicationWindow，勿用 Overlay.overlay
        anchors.centerIn: parent
        width: 360
        padding: 16
        z: 10000
        standardButtons: Dialog.Ok | Dialog.Cancel

        // 显式 contentItem + 固定输入高度：避免内容区高度算错，TextField 只露出上缘
        contentItem: TextField {
            id: nameInputField
            implicitWidth: nameInputDialog.availableWidth
            implicitHeight: 36
            placeholderText: qsTr("名称")
            selectByMouse: true
            onAccepted: nameInputDialog.accept()
        }

        onOpened: {
            Qt.callLater(function () {
                nameInputField.forceActiveFocus();
                nameInputField.selectAll();
            });
        }
        onAccepted: {
            const name = nameInputField.text.trim();
            if (name.length === 0)
                return;
            if (mode === "folder")
                filesPage.finishNewFolder(name);
            else if (mode === "text")
                filesPage.finishNewText(name);
            else if (mode === "rename")
                filesPage.finishRename(name);
        }
    }

    Dialog {
        id: trashConfirmDialog
        property string targetPath: ""
        property string targetName: ""
        title: qsTr("移到废纸篓")
        modal: true
        focus: true
        anchors.centerIn: parent
        width: 400
        padding: 16
        z: 10000
        standardButtons: Dialog.Yes | Dialog.No

        contentItem: Label {
            wrapMode: Text.Wrap
            width: trashConfirmDialog.availableWidth
            text: trashConfirmDialog.targetName.length > 0
                  ? qsTr("确定将「%1」移到废纸篓吗？").arg(trashConfirmDialog.targetName)
                  : qsTr("确定将所选项目移到废纸篓吗？")
        }

        onAccepted: filesPage.finishTrashSelection()
    }

    ContextualCommandBar {
        id: commandBar
        anchors.top: topToolbar.bottom
        anchors.left: leftNavView.right
        anchors.right: parent.right
        profile: filesPage.commandBarProfile
        host: filesPage
    }

    Rectangle {
        id: errorBar
        visible: activeSession && activeSession.lastError.length > 0
        color: "#FFF3CD"
        anchors.top: commandBar.bottom
        anchors.left: leftNavView.right
        anchors.right: parent.right
        height: visible ? 28 : 0
        Text {
            anchors.fill: parent
            anchors.leftMargin: 12
            verticalAlignment: Text.AlignVCenter
            color: "#856404"
            text: activeSession ? activeSession.lastError : ""
            elide: Text.ElideRight
        }
    }

    // 应用级主侧栏：全高；顶区留给固定展开钮
    Rectangle {
        id: leftNavView
        color: "#FFFFFF"
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: filesPage.sidebarVisible ? filesPage.sidebarWidth : 0
        clip: true
        z: 1

        BookmarkViewModel {
            id: bookmarkListModel
            onBookmarksChanged: filesPage.refreshStarState()
        }

        Item {
            id: sidebarHeader
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: filesPage.tabBarHeight
        }

        TextField {
            id: bookmarkSearch
            anchors.top: sidebarHeader.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            anchors.topMargin: 8
            height: 28
            placeholderText: qsTr("搜索收藏…")
            selectByMouse: true
            onTextChanged: bookmarkListModel.filterQuery = text
        }

        ListView {
            id: bookmarkList
            anchors.top: bookmarkSearch.bottom
            anchors.topMargin: 4
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            model: bookmarkListModel
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            delegate: Item {
                width: ListView.view ? ListView.view.width : 200
                height: 40

                Rectangle {
                    id: rowBg
                    color: "#FFFFFF"
                    anchors.fill: parent

                    // 类型图标
                    Item {
                        id: kindIcon
                        anchors.left: parent.left
                        anchors.leftMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        width: 18
                        height: 18

                        // 目录
                        Canvas {
                            anchors.fill: parent
                            visible: model.kind === "directory"
                            onPaint: {
                                var ctx = getContext("2d");
                                ctx.clearRect(0, 0, width, height);
                                ctx.fillStyle = "#333333";
                                ctx.fillRect(1, 5, 16, 11);
                                ctx.fillRect(1, 3, 7, 3);
                            }
                            Component.onCompleted: requestPaint()
                        }
                        // 文件
                        Canvas {
                            anchors.fill: parent
                            visible: model.kind === "file"
                            onPaint: {
                                var ctx = getContext("2d");
                                ctx.clearRect(0, 0, width, height);
                                ctx.strokeStyle = "#333333";
                                ctx.lineWidth = 1.5;
                                ctx.strokeRect(3, 1, 12, 16);
                                ctx.beginPath();
                                ctx.moveTo(5, 6); ctx.lineTo(13, 6);
                                ctx.moveTo(5, 9); ctx.lineTo(13, 9);
                                ctx.moveTo(5, 12); ctx.lineTo(11, 12);
                                ctx.stroke();
                            }
                            Component.onCompleted: requestPaint()
                        }
                        // 网页：favicon 或通用图标
                        Image {
                            id: faviconImg
                            anchors.fill: parent
                            visible: model.kind === "web"
                            fillMode: Image.PreserveAspectFit
                            asynchronous: true
                            source: filesPage.faviconForBookmark(model.url, model.kind)
                            opacity: status === Image.Ready ? 1 : 0
                        }
                        Canvas {
                            anchors.fill: parent
                            visible: model.kind === "web" && faviconImg.status !== Image.Ready
                            onPaint: {
                                var ctx = getContext("2d");
                                ctx.clearRect(0, 0, width, height);
                                ctx.strokeStyle = "#333333";
                                ctx.lineWidth = 1.5;
                                ctx.beginPath();
                                ctx.arc(9, 9, 7, 0, Math.PI * 2);
                                ctx.stroke();
                                ctx.beginPath();
                                ctx.moveTo(2, 9); ctx.lineTo(16, 9);
                                ctx.moveTo(9, 2); ctx.lineTo(9, 16);
                                ctx.stroke();
                            }
                            Component.onCompleted: requestPaint()
                        }
                    }

                    Text {
                        id: urlLabel
                        anchors.left: kindIcon.right
                        anchors.right: removeBtn.left
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.leftMargin: 8
                        anchors.rightMargin: 4
                        elide: Text.ElideMiddle
                        color: "#222222"
                        text: model.url
                        ToolTip.visible: urlHover.containsMouse
                        ToolTip.text: model.url
                        ToolTip.delay: 400
                    }

                    MouseArea {
                        id: urlHover
                        anchors.left: kindIcon.right
                        anchors.right: removeBtn.left
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton | Qt.RightButton
                        onEntered: rowBg.color = "#F0F0F0"
                        onExited: rowBg.color = "#FFFFFF"
                        onClicked: (mouse) => {
                            if (mouse.button === Qt.RightButton) {
                                filesPage.bookmarkMenuUrl = model.url;
                                bookmarkContextMenu.popup();
                                return;
                            }
                            filesPage.openBookmarkInCurrentTab(model.url);
                        }
                    }

                    Text {
                        id: removeBtn
                        anchors.right: parent.right
                        anchors.rightMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        width: 16
                        horizontalAlignment: Text.AlignHCenter
                        text: "×"
                        color: removeHover.containsMouse ? "#000000" : "#888888"
                        font.pixelSize: 16
                        MouseArea {
                            id: removeHover
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: {
                                bookmarkListModel.removeBookmark(model.url);
                                filesPage.refreshStarState();
                            }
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
        clip: true
        anchors.top: errorBar.visible ? errorBar.bottom : commandBar.bottom
        anchors.left: leftNavView.right
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        sourceComponent: detailComponent
        onLoaded: {
            if (item && item.navigationSession === undefined && activeSession
                    && !showingWeb) {
                item.navigationSession = activeSession;
            } else if (item && activeSession && !showingWeb) {
                item.navigationSession = activeSession;
            }
        }
    }

    Component {
        id: detailComponent
        FilesDetail {}
    }
    Component {
        id: textPreviewComponent
        TextPreviewPane {}
    }
    Component {
        id: imagePreviewComponent
        ImagePreviewPane {}
    }
    Component {
        id: fileInfoComponent
        FileInfoPane {}
    }


    function detailItem() {
        return (!showingWeb && myLoader.item && myLoader.sourceComponent === detailComponent)
               ? myLoader.item : null;
    }

    function cmdHasSingleSelection() {
        const d = detailItem();
        return !!(d && d.selectedPath && d.selectedPath.length > 0);
    }

    function cmdNewFolder() {
        nameInputDialog.mode = "folder";
        nameInputField.text = qsTr("新建文件夹");
        nameInputDialog.open();
    }
    function cmdNewTextFile() {
        nameInputDialog.mode = "text";
        nameInputField.text = qsTr("新建文本.txt");
        nameInputDialog.open();
    }
    function cmdRenameSelection() {
        const d = detailItem();
        if (!d || !d.selectedPath)
            return;
        nameInputDialog.mode = "rename";
        nameInputDialog.renamePath = d.selectedPath;
        nameInputField.text = d.selectedName;
        nameInputDialog.open();
    }
    function cmdTrashSelection() {
        const d = detailItem();
        if (!d || !d.selectedPath)
            return;
        trashConfirmDialog.targetPath = d.selectedPath;
        trashConfirmDialog.targetName = d.selectedName || "";
        trashConfirmDialog.open();
    }
    function finishTrashSelection() {
        const path = trashConfirmDialog.targetPath;
        if (!path || path.length === 0)
            return;
        const r = fileOps.moveToTrashQml(path);
        if (r.indexOf("ERROR:") === 0) {
            if (activeSession) activeSession.reportError(r.substring(6));
            return;
        }
        if (activeSession) activeSession.reload();
        const d = detailItem();
        if (d && d.clearSelection) d.clearSelection();
        trashConfirmDialog.targetPath = "";
        trashConfirmDialog.targetName = "";
    }
    function finishNewFolder(name) {
        if (!activeSession) return;
        if (fileOps.existsInDir(activeSession.currentPath, name)) {
            activeSession.reportError(qsTr("同名项目已存在"));
            return;
        }
        const created = fileOps.createFolder(activeSession.currentPath, name);
        if (!created || created.length === 0) {
            activeSession.reportError(qsTr("创建文件夹失败"));
            return;
        }
        activeSession.reload();
        const d1 = detailItem();
        if (d1) {
            d1.selectedPath = created;
            d1.selectedName = name;
        }
    }
    function finishNewText(name) {
        if (!activeSession) return;
        let n = name;
        if (n.indexOf(".") < 0) n = n + ".txt";
        if (fileOps.existsInDir(activeSession.currentPath, n)) {
            activeSession.reportError(qsTr("同名项目已存在"));
            return;
        }
        const created = fileOps.createTextFile(activeSession.currentPath, n);
        if (!created || created.length === 0) {
            activeSession.reportError(qsTr("创建文件失败"));
            return;
        }
        activeSession.reload();
        const d2 = detailItem();
        if (d2) {
            d2.selectedPath = created;
            d2.selectedName = n;
        }
    }
    function finishRename(newName) {
        const oldPath = nameInputDialog.renamePath;
        if (!oldPath) return;
        const r = fileOps.renamePathQml(oldPath, newName);
        if (r.indexOf("ERROR:") === 0) {
            if (activeSession) activeSession.reportError(r.substring(6));
            return;
        }
        if (activeSession) {
            // 若重命名的是当前打开文件
            if (activeSession.currentPath === oldPath) {
                activeSession.submitAddress(r);
            } else {
                activeSession.reload();
            }
        }
        const d = detailItem();
        if (d) {
            d.selectedPath = r;
            d.selectedName = newName;
        }
    }
    function cmdRenameCurrent() {
        if (!activeSession || activeSession.contentKind !== "file") return;
        if (activeSession.localMode === "directory") return;
        nameInputDialog.mode = "rename";
        nameInputDialog.renamePath = activeSession.currentPath;
        const p = activeSession.currentPath;
        const idx = Math.max(p.lastIndexOf("/"), p.lastIndexOf("\\"));
        nameInputField.text = idx >= 0 ? p.substring(idx + 1) : p;
        nameInputDialog.open();
    }
    function cmdWebZoomIn() { if (showingWeb && myLoader.item && myLoader.item.zoomIn) myLoader.item.zoomIn(); }
    function cmdWebZoomOut() { if (showingWeb && myLoader.item && myLoader.item.zoomOut) myLoader.item.zoomOut(); }
    function cmdWebZoomReset() { if (showingWeb && myLoader.item && myLoader.item.zoomReset) myLoader.item.zoomReset(); }
    function cmdTextFontLarger() { if (myLoader.item && myLoader.item.bumpFont) myLoader.item.bumpFont(1); }
    function cmdTextFontSmaller() { if (myLoader.item && myLoader.item.bumpFont) myLoader.item.bumpFont(-1); }
    function cmdTextFontReset() { if (myLoader.item && myLoader.item.resetFont) myLoader.item.resetFont(); }
    function cmdImageZoomIn() { if (myLoader.item && myLoader.item.zoomIn) myLoader.item.zoomIn(); }
    function cmdImageZoomOut() { if (myLoader.item && myLoader.item.zoomOut) myLoader.item.zoomOut(); }
    function cmdImageZoomFit() { if (myLoader.item && myLoader.item.zoomFit) myLoader.item.zoomFit(); }
    function cmdPdfZoomIn() { if (myLoader.item && myLoader.item.zoomIn) myLoader.item.zoomIn(); }
    function cmdPdfZoomOut() { if (myLoader.item && myLoader.item.zoomOut) myLoader.item.zoomOut(); }
    function cmdPdfOpenExternal() {
        if (!activeSession || typeof pdfLauncher === "undefined" || !pdfLauncher)
            return;
        if (!pdfLauncher.openFile(activeSession.currentPath)) {
            activeSession.reportError(pdfLauncher.lastError && pdfLauncher.lastError.length > 0
                                      ? pdfLauncher.lastError
                                      : qsTr("无法在独立窗口中打开 PDF"));
        }
    }


    Component.onCompleted: {
        createTab(true);
        refreshStarState();
    }

    Connections {
        target: (typeof languageManager !== "undefined") ? languageManager : null
        function onLanguageChanged() {
            for (let i = 0; i < filesPage.tabs.length; ++i) {
                filesPage.refreshTabTitleAt(i);
            }
        }
    }
}

