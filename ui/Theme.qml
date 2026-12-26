pragma Singleton

import QtQuick

// The design tokens from DESIGN.md. Apps use these and never write colours or sizes themselves.
QtObject {
    readonly property bool dark: ColorScheme.dark

    // Colours. window matches the Cutelicious title bar, so the two read as one surface.
    readonly property color window: dark ? "#383c4a" : "#f5f6f7"
    readonly property color surface: dark ? "#404552" : "#ffffff"
    readonly property color border: dark ? "#505666" : "#dcdce2"
    readonly property color hover: dark ? "#4a5060" : "#ececf0"
    readonly property color pressed: dark ? "#555c6e" : "#dedee4"
    readonly property color text: dark ? "#e6e9ef" : "#333333"
    readonly property color subtleText: dark ? "#b4bbc8" : "#63636d"
    readonly property color accent: "#3689e6"
    readonly property color accentFill: dark ? "#2a70c4" : "#2873c9"
    readonly property color accentFillHover: dark ? "#2566b5" : "#2167b8"
    readonly property color accentText: "#ffffff"

    // Spacing: multiples of 6.
    readonly property int spaceS: 6
    readonly property int space: 12
    readonly property int spaceL: 24

    readonly property int radiusS: 6   // buttons
    readonly property int radius: 10   // cards, same as window corners

    // Text sizes follow the user's font setting.
    readonly property real baseSize: Application.font.pointSize > 0 ? Application.font.pointSize : 10
    readonly property real titleSize: baseSize * 1.6
    readonly property real smallSize: baseSize * 0.9

    readonly property int controlHeight: 34
    readonly property int quick: 120   // ms, colour changes
}
