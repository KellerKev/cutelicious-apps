import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import Cutelicious.Ui

ColumnLayout {
    id: root

    required property var apps
    readonly property var app: apps.app
    readonly property bool busy: !["", "done", "failed"].includes(apps.job)

    spacing: Window.height < 500 ? Theme.space : Theme.spaceL

    Button {
        text: qsTr("Back")
        onClicked: root.apps.close()
    }
    RowLayout {
        spacing: Theme.space
        AppIcon {
            size: 64
            source: root.app.icon ?? ""
            name: root.app.name ?? ""
        }
        ColumnLayout {
            spacing: 2
            Text {
                Layout.fillWidth: true
                text: root.app.name ?? ""
                textFormat: Text.PlainText
                color: Theme.text
                font { pointSize: Theme.titleSize; weight: Font.DemiBold }
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                text: root.app.summary ?? ""
                textFormat: Text.PlainText
                color: Theme.subtleText
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }
        }
    }
    RowLayout {
        spacing: Theme.space
        Button {
            visible: !root.app.installed
            enabled: !root.busy
            primary: true
            text: qsTr("Install")
            onClicked: root.apps.install()
        }
        Button {
            visible: root.app.canOpen ?? false
            primary: true
            text: qsTr("Open")
            onClicked: root.apps.launch()
        }
        Button {
            visible: root.app.installed ?? false
            enabled: !root.busy
            text: qsTr("Remove")
            onClicked: root.apps.remove()
        }
    }
    Flickable {
        id: flick
        Layout.fillWidth: true
        Layout.fillHeight: true
        contentHeight: texts.implicitHeight
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        T.ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: texts
            width: flick.width - Theme.space - Theme.spaceS
            spacing: Theme.space
            Text {
                Layout.fillWidth: true
                visible: text !== ""
                text: root.app.description ?? ""
                textFormat: Text.StyledText
                color: Theme.text
                wrapMode: Text.Wrap
                lineHeight: 1.2
            }
            Text {
                Layout.fillWidth: true
                text: [root.app.developer && (!root.app.snap ? qsTr("By %1") : root.app.verified ? qsTr("By %1 (verified)")
                           : qsTr("By %1 (not verified)")).arg(root.app.developer),
                       root.app.license && qsTr("License: %1").arg(root.app.license),
                       (root.app.snap ? qsTr("Snap: %1") : qsTr("Package: %1")).arg(root.app.package ?? ""),
                       root.app.classic && qsTr("Runs without a sandbox, with access to all your files")].filter(t => t).join("\n")
                textFormat: Text.PlainText
                color: Theme.subtleText
                font.pointSize: Theme.smallSize
                wrapMode: Text.Wrap
            }
            Button {
                visible: (root.app.homepage ?? "") !== ""
                text: qsTr("Visit website")
                onClicked: Qt.openUrlExternally(root.app.homepage)
            }
        }
    }
}
