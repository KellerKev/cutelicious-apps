import QtQuick
import QtQuick.Templates as T

// One line of a sidebar. The chosen one is checked.
T.AbstractButton {
    id: root
    implicitWidth: 160
    implicitHeight: Theme.controlHeight
    leftPadding: Theme.space
    rightPadding: Theme.space
    font { family: Application.font.family; pointSize: Theme.baseSize; weight: checked ? Font.DemiBold : Font.Normal }
    Accessible.role: Accessible.PageTab
    Accessible.name: text

    contentItem: Text {
        text: root.text
        font: root.font
        color: Theme.text
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: Rectangle {
        radius: Theme.radiusS
        color: root.checked || root.down ? Theme.pressed : root.hovered ? Theme.hover : "transparent"
        border { width: root.visualFocus ? 2 : 0; color: Theme.accent }
    }
}
