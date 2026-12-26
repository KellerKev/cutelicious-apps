import QtQuick
import QtQuick.Layouts
import Cutelicious.Ui

Item {
    id: root

    required property string name
    required property string version
    required property string summary
    required property string size

    implicitHeight: content.implicitHeight + 2 * Theme.space
    Accessible.role: Accessible.ListItem
    Accessible.name: name + ", " + summary

    RowLayout {
        id: content
        anchors {
            left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter
            leftMargin: Theme.space; rightMargin: Theme.space + Theme.spaceS // room for the scroll bar
        }
        spacing: Theme.space

        ColumnLayout {
            spacing: 2
            Text {
                Layout.fillWidth: true
                text: root.name
                color: Theme.text
                font.weight: Font.Medium
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                text: root.summary
                color: Theme.subtleText
                font.pointSize: Theme.smallSize
                elide: Text.ElideRight
            }
        }
        ColumnLayout {
            Layout.preferredWidth: 130
            Layout.maximumWidth: 130
            spacing: 2
            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                text: root.version
                color: Theme.subtleText
                font.pointSize: Theme.smallSize
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                text: root.size
                color: Theme.subtleText
                font.pointSize: Theme.smallSize
            }
        }
    }
}
