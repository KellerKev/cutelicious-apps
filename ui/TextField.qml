import QtQuick
import QtQuick.Templates as T

T.TextField {
    id: root
    implicitWidth: 240
    implicitHeight: Theme.controlHeight
    leftPadding: Theme.space
    rightPadding: Theme.space
    verticalAlignment: TextInput.AlignVCenter
    font { family: Application.font.family; pointSize: Theme.baseSize }
    color: Theme.text
    placeholderTextColor: Theme.subtleText
    selectionColor: Theme.accentFill
    selectedTextColor: Theme.accentText
    selectByMouse: true
    Accessible.name: placeholderText

    Text {
        anchors { fill: parent; leftMargin: root.leftPadding; rightMargin: root.rightPadding }
        verticalAlignment: Text.AlignVCenter
        visible: root.text === "" && root.preeditText === ""
        text: root.placeholderText
        font: root.font
        color: Theme.subtleText
        elide: Text.ElideRight
    }

    background: Rectangle {
        radius: Theme.radiusS
        color: Theme.surface
        border.width: root.activeFocus ? 2 : 1
        border.color: root.activeFocus ? Theme.accent : Theme.border
    }
}
