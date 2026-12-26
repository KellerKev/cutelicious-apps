import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import Cutelicious.Ui

Window {
    id: root

    required property var updates
    readonly property string status: updates.state

    width: 680
    height: 560
    minimumWidth: 480
    minimumHeight: 400
    visible: true
    title: qsTr("Updates")
    color: Theme.window

    readonly property bool installing: status === "installing"
    readonly property bool showBar: installing && updates.percent >= 0
    readonly property bool busy: ["checking", "preparing", "installing"].includes(status)
    readonly property bool failed: ["failed", "installfailed"].includes(status)

    function heading(): string {
        switch (status) {
        case "checking": return qsTr("Checking for updates")
        case "failed": return qsTr("Could not check for updates")
        case "current": return qsTr("Everything is up to date")
        case "preparing": return qsTr("Preparing the updates")
        case "confirm": return qsTr("Some software has to be removed")
        case "installed": return qsTr("The updates are installed")
        case "installfailed": return qsTr("Could not install all updates")
        case "installing":
            switch (updates.step) {
            case "password": return qsTr("Waiting for your password")
            case "others": return qsTr("Waiting for another installation")
            case "downloading": return qsTr("Downloading updates")
            case "installing": return qsTr("Installing updates")
            }
            return qsTr("Preparing the updates")
        }
        if (updates.available === 0)
            return qsTr("Some updates are held back")
        return updates.available === 1 ? qsTr("1 update available")
                                       : qsTr("%1 updates available").arg(updates.available)
    }

    function subheading(): string {
        switch (status) {
        case "checking": return qsTr("This can take a minute.")
        case "failed": return qsTr("Check your internet connection and try again.")
        case "current": return qsTr("There is nothing to do.")
        case "preparing": return qsTr("Nothing is being changed yet.")
        case "confirm": return qsTr("The updates can only be installed if this is removed:")
        case "installed":
            if (updates.restartNeeded)
                return qsTr("Restart the computer when it suits you, so that all of them take effect.")
            return updates.installed === 1 ? qsTr("1 update was installed.")
                                           : qsTr("%1 updates were installed.").arg(updates.installed)
        case "installfailed": return qsTr("Check again to see which updates are left.")
        case "installing":
            return updates.step === "installing"
                ? qsTr("You can keep working. Please leave the computer switched on.")
                : updates.step === "others" ? qsTr("It continues by itself when the other one is done.")
                : qsTr("You can keep working.")
        }
        const parts = []
        if (updates.security > 0)
            parts.push(updates.security === 1 ? qsTr("1 security update")
                                              : qsTr("%1 security updates").arg(updates.security))
        if (updates.downloadSize)
            parts.push(qsTr("%1 to download").arg(updates.downloadSize))
        return parts.join("  ·  ")
    }

    ColumnLayout {
        anchors { fill: parent; margins: Theme.spaceL }
        spacing: Theme.spaceL

        RowLayout {
            visible: root.status === "available"
            Layout.fillWidth: true
            spacing: Theme.space

            Image {
                source: "qrc:/qt/qml/Cutelicious/Ui/icons/update.svg"
                sourceSize { width: 48; height: 48 }
            }
            ColumnLayout {
                spacing: 2
                Text {
                    Layout.fillWidth: true
                    text: root.heading()
                    color: Theme.text
                    font.pointSize: Theme.titleSize
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    text: root.subheading()
                    visible: text !== ""
                    color: Theme.subtleText
                    wrapMode: Text.Wrap
                }
            }
        }

        Rectangle {
            visible: root.status === "available"
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radius
            color: Theme.surface
            border { width: 1; color: Theme.border }

            ListView {
                id: list
                anchors { fill: parent; margins: 1 }
                clip: true
                model: root.updates
                boundsBehavior: Flickable.StopAtBounds
                activeFocusOnTab: true
                T.ScrollBar.vertical: ScrollBar {}

                delegate: UpdateRow {
                    required property int index
                    width: ListView.view.width
                    Rectangle {
                        visible: parent.index > 0 && parent.ListView.previousSection === parent.ListView.section
                        width: parent.width
                        height: 1
                        color: Theme.border
                    }
                }

                section.property: "kind"
                section.delegate: Text {
                    required property string section
                    leftPadding: Theme.space
                    topPadding: Theme.space
                    bottomPadding: Theme.spaceS
                    text: section === "security" ? qsTr("Security updates")
                        : section === "heldback" ? qsTr("Held back for now") : qsTr("Other updates")
                    color: Theme.text
                    font.weight: Font.DemiBold
                    Accessible.role: Accessible.Heading
                }
            }
        }

        RowLayout {
            visible: root.status === "available"
            Layout.fillWidth: true
            spacing: Theme.space

            Item { Layout.fillWidth: true }
            Button {
                text: qsTr("Check again")
                onClicked: root.updates.check(true)
            }
            Button {
                visible: root.updates.available > 0
                primary: true
                text: qsTr("Install updates")
                onClicked: root.updates.install()
            }
        }

        // One calm message in the middle when there is no list to show.
        ColumnLayout {
            visible: root.status !== "available"
            Layout.alignment: Qt.AlignCenter
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.space

            Item { Layout.fillHeight: true }
            BusyDots {
                visible: root.busy && !root.showBar
                Layout.alignment: Qt.AlignHCenter
                Layout.bottomMargin: Theme.space
            }
            Image {
                visible: !root.busy
                Layout.alignment: Qt.AlignHCenter
                source: "qrc:/qt/qml/Cutelicious/Ui/icons/"
                        + (root.failed ? "error" : root.status === "confirm" ? "update" : "ok") + ".svg"
                sourceSize { width: 80; height: 80 }
            }
            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: root.heading()
                color: Theme.text
                font.pointSize: Theme.titleSize
                font.weight: Font.DemiBold
                wrapMode: Text.Wrap
            }
            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: root.subheading()
                color: Theme.subtleText
                wrapMode: Text.Wrap
            }
            ProgressBar {
                id: bar
                visible: root.showBar
                Layout.alignment: Qt.AlignHCenter
                Layout.fillWidth: true
                Layout.maximumWidth: 360
                Layout.topMargin: Theme.space
                to: 100
                value: root.updates.percent
                Accessible.name: root.heading()
            }
            Text { // keeps its place, so that nothing jumps between packages
                visible: root.installing
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: root.updates.packageName
                textFormat: Text.PlainText
                color: Theme.subtleText
                font.pointSize: Theme.smallSize
                elide: Text.ElideRight
            }
            Flickable { // all names, however many: nobody should agree to a shortened list
                visible: root.status === "confirm"
                Layout.fillWidth: true
                Layout.fillHeight: true // shrinks in a small window, so that the buttons stay visible
                Layout.minimumHeight: Math.min(removals.implicitHeight, 48)
                Layout.preferredHeight: Math.min(removals.implicitHeight, 120)
                Layout.maximumHeight: Layout.preferredHeight
                contentHeight: removals.implicitHeight
                boundsBehavior: Flickable.StopAtBounds
                clip: true
                T.ScrollBar.vertical: ScrollBar {}
                Text {
                    id: removals
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    text: root.updates.removals.join(", ")
                    textFormat: Text.PlainText
                    color: Theme.text
                    font.weight: Font.Medium
                    wrapMode: Text.Wrap
                }
            }
            Text { // the technical reason, for whoever has to help
                visible: root.failed && text !== ""
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: root.updates.error
                textFormat: Text.PlainText
                color: Theme.subtleText
                font.pointSize: Theme.smallSize
                wrapMode: Text.Wrap
                maximumLineCount: 4
                elide: Text.ElideRight
            }
            RowLayout {
                visible: root.status !== "checking" && root.status !== "preparing"
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: Theme.space
                spacing: Theme.space

                Button {
                    visible: root.installing || root.status === "confirm"
                    enabled: root.status === "confirm" || root.updates.canCancel
                    text: qsTr("Cancel")
                    onClicked: root.updates.cancel()
                }
                Button {
                    visible: root.status === "confirm"
                    primary: true
                    text: qsTr("Remove and install")
                    onClicked: root.updates.confirm()
                }
                Button {
                    visible: !root.installing && root.status !== "confirm"
                    primary: root.failed
                    text: root.status === "failed" ? qsTr("Try again") : qsTr("Check again")
                    onClicked: root.updates.check(true)
                }
            }
            Item { Layout.fillHeight: true }
        }
    }
}
