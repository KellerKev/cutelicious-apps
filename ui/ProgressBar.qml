import QtQuick
import QtQuick.Templates as T

// For waiting with a known end. Without one, use BusyDots.
T.ProgressBar {
    id: root
    implicitWidth: 240
    implicitHeight: 8

    background: Rectangle {
        radius: height / 2
        color: Theme.pressed
    }
    contentItem: Item {
        Rectangle {
            width: Math.max(parent.height, parent.width * root.visualPosition)
            height: parent.height
            radius: height / 2
            color: Theme.accent
        }
    }
}
