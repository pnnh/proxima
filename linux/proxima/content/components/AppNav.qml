import QtQuick 2.15

/**
 * 导航图标组。FilesPage 已直接接线后退/前进/刷新；
 * 本组件保留为可复用装饰/可选嵌入，点击信号可外接。
 */
Row {
    id: appNav
    spacing: 4

    signal backClicked()
    signal upClicked()
    signal forwardClicked()

    property bool canGoBack: false
    property bool canGoForward: false

    Image {
        width: 20
        height: 20
        opacity: canGoBack ? 1.0 : 0.3
        source: "qrc:/qt/qml/quick/content/assets/icons/files/back.svg"
        MouseArea {
            anchors.fill: parent
            enabled: canGoBack
            onClicked: appNav.backClicked()
        }
    }
    Image {
        width: 20
        height: 20
        source: "qrc:/qt/qml/quick/content/assets/icons/files/up.svg"
        MouseArea {
            anchors.fill: parent
            onClicked: appNav.upClicked()
        }
    }
    Image {
        width: 20
        height: 20
        opacity: canGoForward ? 1.0 : 0.3
        source: "qrc:/qt/qml/quick/content/assets/icons/files/forward.svg"
        MouseArea {
            anchors.fill: parent
            enabled: canGoForward
            onClicked: appNav.forwardClicked()
        }
    }
}
