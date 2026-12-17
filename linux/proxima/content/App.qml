import QtQuick 2.15
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import "pages"
import "pages/files"
import "pages/notes"
import "pages/images"
import "pages/password"
import "pages/uuid"
import "pages/settings"

Rectangle {
    id: appItem
    anchors.fill: parent
    color: "#f8f8f8"
    radius: 8
    opacity: 1

    property string routeUrl: "/"
    property bool showingSettings: false

    function routeUrlToItem(url: string): Item {
        console.log('routeUrlToItem', url)
        if (url === "/") {
            myLoader.sourceComponent = homePage
        } else if (url === "/files") {
            myLoader.sourceComponent = filesPage
        } else if (url === "/notes") {
            myLoader.sourceComponent = notesPage
        } else if (url === "/images") {
            myLoader.sourceComponent = imagesPage
        } else if (url === "/password") {
            myLoader.sourceComponent = passwordPage
        } else if (url === "/uuid") {
            myLoader.sourceComponent = uuidPage
        }
    }

    Loader {
        id: myLoader
        width: parent.width
        height: parent.height
        visible: !appItem.showingSettings
    }
    Component.onCompleted: myLoader.sourceComponent = filesPage

    Connections {
        target: myLoader.item
        ignoreUnknownSignals: true
        function onOpenSettingsRequested() {
            appItem.showingSettings = true
        }
    }

    SettingsPage {
        id: settingsPage
        anchors.fill: parent
        visible: appItem.showingSettings
        z: 100
        onBackRequested: appItem.showingSettings = false
    }

    Component {
        id: homePage
        Home {
        }
    }
    Component {
        id: filesPage
        FilesPage {
        }
    }
    Component {
        id: notesPage
        NotesPage {
        }
    }
    Component {
        id: imagesPage
        ImagesPage {
        }
    }
    Component {
        id: passwordPage
        PasswordPage {
        }
    }
    Component {
        id: uuidPage
        UUIDPage {
        }
    }
}
