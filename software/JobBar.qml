import QtQuick
import QtQuick.Layouts
import Cutelicious.Ui

// What is being installed or removed. Stays at the bottom while the user looks around.
Rectangle {
    id: root
    objectName: "jobBar"

    required property var apps
    readonly property string job: apps.job
    readonly property bool ended: ["done", "failed"].includes(job)

    visible: ["preparing", "working", "done", "failed"].includes(job)
    implicitHeight: content.implicitHeight + 2 * Theme.space
    radius: Theme.radius
    color: Theme.surface
    border { width: 1; color: Theme.border }

    function title(): string {
        const removing = apps.jobAction === "remove"
        const name = apps.jobName
        switch (job) {
        case "preparing": return qsTr("Preparing %1").arg(name)
        case "done": return (removing ? qsTr("%1 was removed") : qsTr("%1 is installed")).arg(name)
        case "failed": return (removing ? qsTr("Could not remove %1") : qsTr("Could not install %1")).arg(name)
        }
        switch (apps.step) {
        case "password": return qsTr("Waiting for your password")
        case "others": return qsTr("Waiting for another installation")
        case "downloading": return qsTr("Downloading %1").arg(name)
        case "installing": return (removing ? qsTr("Removing %1") : qsTr("Installing %1")).arg(name)
        }
        return qsTr("Preparing %1").arg(name)
    }

    RowLayout {
        id: content
        anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; margins: Theme.space }
        spacing: Theme.space

        ColumnLayout {
            spacing: Theme.spaceS
            Text {
                Layout.fillWidth: true
                text: root.title()
                textFormat: Text.PlainText
                color: Theme.text
                font.weight: Font.Medium
                elide: Text.ElideRight
            }
            ProgressBar {
                visible: !root.ended
                Layout.fillWidth: true
                to: 100
                value: Math.max(0, root.apps.percent)
                Accessible.name: root.title()
            }
            Text {
                visible: text !== ""
                Layout.fillWidth: true
                text: root.job === "failed" ? root.apps.error
                    : root.job === "done" && root.apps.restartNeeded ? qsTr("Restart the computer when it suits you.") : ""
                textFormat: Text.PlainText
                color: Theme.subtleText
                font.pointSize: Theme.smallSize
                wrapMode: Text.Wrap
                maximumLineCount: 3
                elide: Text.ElideRight
            }
        }
        Button {
            visible: !root.ended
            enabled: root.apps.canCancel
            text: qsTr("Cancel")
            onClicked: root.apps.cancel()
        }
        Button {
            visible: root.ended
            text: qsTr("Close")
            onClicked: root.apps.dismiss()
        }
    }
}
