import QtQuick
import QtQuick.Templates as T

T.ScrollBar {
    id: root
    implicitWidth: 10
    padding: 2
    visible: size < 1
    minimumSize: 0.1

    contentItem: Rectangle {
        implicitWidth: 6
        radius: 3
        color: Theme.subtleText
        opacity: root.pressed ? 0.8 : root.hovered ? 0.6 : 0.35
    }
}
