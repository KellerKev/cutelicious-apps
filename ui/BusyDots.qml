import QtQuick

// Three calm dots. Animates only while visible, so it costs nothing otherwise.
Row {
    id: root
    spacing: 8

    Repeater {
        model: 3
        Rectangle {
            id: dot
            required property int index
            width: 12; height: 12; radius: 6
            color: Theme.accent
            opacity: 0.25

            SequentialAnimation on opacity {
                running: root.visible
                loops: Animation.Infinite
                PauseAnimation { duration: dot.index * 180 }
                NumberAnimation { to: 1; duration: 300 }
                NumberAnimation { to: 0.25; duration: 300 }
                PauseAnimation { duration: (2 - dot.index) * 180 + 200 }
            }
        }
    }
}
