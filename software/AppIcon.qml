import QtQuick
import Cutelicious.Ui

// The app's own icon, or its first letter if it has none.
Item {
    id: root
    property string source
    property string name
    property int size: 48
    implicitWidth: size
    implicitHeight: size

    Image {
        id: image
        anchors.fill: parent
        source: root.source
        sourceSize { width: root.size; height: root.size }
        fillMode: Image.PreserveAspectFit
        asynchronous: true
    }
    Rectangle {
        visible: root.source === "" || image.status === Image.Error
                 || (image.status === Image.Loading && root.source.startsWith("https:"))
        anchors.fill: parent
        radius: Theme.radius
        color: Theme.pressed
        Text {
            anchors.centerIn: parent
            text: root.name.charAt(0).toUpperCase()
            color: Theme.text
            font { pixelSize: root.size / 2; weight: Font.DemiBold }
        }
    }
}
