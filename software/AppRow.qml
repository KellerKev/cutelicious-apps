import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import Cutelicious.Ui

T.ItemDelegate {
    id: root

    required property int index
    required property string appId
    required property string name
    required property string summary
    required property string iconSource
    required property bool installed
    required property bool snap

    implicitHeight: 48 + 2 * Theme.space
    Accessible.name: name + ", " + summary

    rightPadding: Theme.space + Theme.spaceS // room for the scroll bar
    contentItem: RowLayout {
        spacing: Theme.space
        AppIcon {
            Layout.leftMargin: Theme.space
            source: root.iconSource
            name: root.name
        }
        ColumnLayout {
            spacing: 2
            Text {
                Layout.fillWidth: true
                text: root.name
                textFormat: Text.PlainText
                color: Theme.text
                font.weight: Font.Medium
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                text: root.summary
                textFormat: Text.PlainText
                color: Theme.subtleText
                font.pointSize: Theme.smallSize
                elide: Text.ElideRight
            }
        }
        Text {
            visible: text !== ""
            text: [root.snap && "Snap", root.installed && qsTr("Installed")].filter(t => t).join(" · ")
            color: Theme.subtleText
            font.pointSize: Theme.smallSize
        }
    }
    background: Rectangle {
        color: root.down ? Theme.pressed : root.hovered || root.highlighted || root.visualFocus ? Theme.hover : "transparent"
        Rectangle {
            visible: root.index > 0
            width: parent.width
            height: 1
            color: Theme.border
        }
    }
}
