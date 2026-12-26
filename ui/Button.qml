import QtQuick
import QtQuick.Templates as T

T.Button {
    id: root

    // At most one primary button per window: the thing most people want to do next.
    property bool primary: false

    implicitWidth: Math.max(96, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Theme.controlHeight
    leftPadding: 16
    rightPadding: 16
    font { family: Application.font.family; pointSize: Theme.baseSize; weight: Font.Medium }
    opacity: enabled ? 1 : 0.5
    Accessible.name: text

    contentItem: Text {
        text: root.text
        font: root.font
        color: root.primary ? Theme.accentText : Theme.text
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        radius: Theme.radiusS
        color: root.primary ? (root.hovered || root.down ? Theme.accentFillHover : Theme.accentFill)
                            : root.down ? Theme.pressed : root.hovered ? Theme.hover : Theme.surface
        border.width: root.primary ? 0 : 1
        border.color: Theme.border
        Behavior on color { ColorAnimation { duration: Theme.quick } }

        Rectangle { // keyboard focus
            anchors { fill: parent; margins: -3 }
            radius: parent.radius + 3
            color: "transparent"
            border { width: 2; color: Theme.accent }
            visible: root.visualFocus
        }
    }
}
