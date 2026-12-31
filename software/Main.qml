import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import Cutelicious.Ui

Window {
    id: root

    required property var apps
    readonly property bool confirming: apps.job === "confirm"
    readonly property bool showsApp: !confirming && apps.app.name !== undefined
    readonly property bool showsList: !confirming && !showsApp

    width: 860
    height: 600
    minimumWidth: 480
    minimumHeight: 400
    visible: true
    title: qsTr("Software")
    color: Theme.window

    readonly property var categories: [
        ["", qsTr("All apps")], ["installed", qsTr("Installed")],
        ["internet", qsTr("Internet")], ["office", qsTr("Office")], ["graphics", qsTr("Graphics")],
        ["media", qsTr("Sound and video")], ["games", qsTr("Games")], ["education", qsTr("Learning")],
        ["development", qsTr("Development")], ["utilities", qsTr("Tools")], ["system", qsTr("System")]
    ]

    Shortcut { sequences: [StandardKey.Find]; onActivated: search.forceActiveFocus(Qt.ShortcutFocusReason) }
    Shortcut { sequences: ["Escape", StandardKey.Back]; enabled: root.showsApp; onActivated: root.apps.close() }

    RowLayout {
        anchors { fill: parent; margins: Theme.spaceL }
        spacing: Theme.spaceL

        Flickable {
            Layout.fillHeight: true
            Layout.preferredWidth: root.width < 700 ? 130 : 180
            contentHeight: nav.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            clip: true
            T.ScrollBar.vertical: ScrollBar {}
            visible: !root.confirming // a question needs the whole window

            Column {
                id: nav
                width: parent.width
                spacing: 2
                Repeater {
                    model: root.categories
                    NavItem {
                        required property var modelData
                        width: nav.width
                        text: modelData[1]
                        checked: root.apps.category === modelData[0]
                        onClicked: {
                            root.apps.close()
                            root.apps.category = modelData[0]
                        }
                    }
                }
            }
        }

        ColumnLayout {
            spacing: Theme.space

            TextField {
                id: search
                visible: root.showsList
                Layout.fillWidth: true
                focus: true
                Component.onCompleted: text = root.apps.query
                placeholderText: qsTr("Search apps")
                onTextEdited: root.apps.query = text
                Keys.onDownPressed: list.forceActiveFocus(Qt.TabFocusReason)
                Keys.onEscapePressed: { clear(); root.apps.query = "" }
            }
            Rectangle {
                visible: root.showsList && root.apps.count > 0
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: Theme.radius
                color: Theme.surface
                border { width: 1; color: Theme.border }

                ListView {
                    id: list
                    anchors { fill: parent; margins: 1 }
                    clip: true
                    model: root.apps
                    reuseItems: true
                    boundsBehavior: Flickable.StopAtBounds
                    activeFocusOnTab: true
                    keyNavigationEnabled: true
                    T.ScrollBar.vertical: ScrollBar {}
                    Keys.onReturnPressed: if (currentItem) root.apps.show(currentItem.appId)
                    delegate: AppRow {
                        width: ListView.view.width
                        highlighted: ListView.isCurrentItem && ListView.view.activeFocus
                        onClicked: root.apps.show(appId)
                    }
                }
            }
            ColumnLayout { // loading, or nothing to show
                visible: root.showsList && root.apps.count === 0
                spacing: Theme.space
                Item { Layout.fillHeight: true }
                BusyDots {
                    visible: !root.apps.ready || root.apps.searching
                    Layout.alignment: Qt.AlignHCenter
                }
                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: !root.apps.ready ? qsTr("Reading the list of apps")
                        : root.apps.searching ? qsTr("Searching the Snap Store")
                        : root.apps.total === 0 ? qsTr("There is no list of apps yet") : qsTr("No app found")
                    color: Theme.text
                    font { pointSize: Theme.titleSize; weight: Font.DemiBold }
                    wrapMode: Text.Wrap
                }
                Text {
                    visible: root.apps.ready && !root.apps.searching
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: root.apps.total === 0 ? qsTr("Check for updates once, then open this window again.")
                                                : qsTr("Try another word or another group.")
                    color: Theme.subtleText
                    wrapMode: Text.Wrap
                }
                Item { Layout.fillHeight: true }
            }
            AppPage {
                visible: root.showsApp
                apps: root.apps
            }
            ConfirmPage {
                visible: root.confirming
                apps: root.apps
            }
            JobBar {
                Layout.fillWidth: true
                apps: root.apps
            }
        }
    }
}
