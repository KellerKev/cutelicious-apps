import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import Cutelicious.Ui

ColumnLayout {
    id: root

    required property var apps
    readonly property bool removing: apps.jobAction === "remove"

    spacing: Theme.space

    Item { Layout.fillHeight: true }
    Text {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        text: (root.removing ? qsTr("Remove %1?") : qsTr("Install %1?")).arg(root.apps.jobName)
        textFormat: Text.PlainText
        color: Theme.text
        font { pointSize: Theme.titleSize; weight: Font.DemiBold }
        wrapMode: Text.Wrap
    }
    Text {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        text: root.removing ? root.apps.removals.length > 1
                ? qsTr("Careful: other software needs it. All of this will be removed:")
                : qsTr("This will be removed from the computer:")
            : root.apps.fullAccess ? qsTr("Most snaps run in a sandbox. This one does not: it can use all your files, like a normal program. Install it only if you trust its developer.")
            : qsTr("It can only be installed if this is removed:")
        color: Theme.subtleText
        wrapMode: Text.Wrap
    }
    Flickable { // all names, however many: nobody should agree to a shortened list
        visible: root.apps.removals.length > 0
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: Math.min(names.implicitHeight, 48)
        Layout.preferredHeight: Math.min(names.implicitHeight, 200)
        Layout.maximumHeight: Layout.preferredHeight
        contentHeight: names.implicitHeight
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        T.ScrollBar.vertical: ScrollBar {}
        Text {
            id: names
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: root.apps.removals.join(", ")
            textFormat: Text.PlainText
            color: Theme.text
            font.weight: Font.Medium
            wrapMode: Text.Wrap
        }
    }
    RowLayout {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: Theme.space
        spacing: Theme.space
        Button {
            text: qsTr("Cancel")
            onClicked: root.apps.cancel()
        }
        Button {
            primary: true
            text: root.removing ? qsTr("Remove") : root.apps.fullAccess ? qsTr("Install") : qsTr("Remove and install")
            onClicked: root.apps.confirm()
        }
    }
    Item { Layout.fillHeight: true }
}
