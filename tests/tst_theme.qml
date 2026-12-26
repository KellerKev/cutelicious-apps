import QtQuick
import QtTest
import Cutelicious.Ui

TestCase {
    name: "Theme"
    when: windowShown
    visible: true
    width: 300
    height: 100

    Button { id: button; text: "Go" }
    SignalSpy { id: clicks; target: button; signalName: "clicked" }

    function luminance(c) {
        const f = v => v <= 0.04045 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4)
        return 0.2126 * f(c.r) + 0.7152 * f(c.g) + 0.0722 * f(c.b)
    }
    function contrast(a, b) {
        const [x, y] = [luminance(a), luminance(b)].sort((p, q) => q - p)
        return (x + 0.05) / (y + 0.05)
    }

    // DESIGN.md promises at least 4.5:1 for all text, in both modes.
    function test_contrast_data() {
        return [{ tag: "light", mode: ColorScheme.Light }, { tag: "dark", mode: ColorScheme.Dark }]
    }
    function test_contrast(data) {
        ColorScheme.mode = data.mode
        compare(Theme.dark, data.tag === "dark")
        for (const [text, back] of [["text", "window"], ["text", "surface"], ["text", "hover"], ["text", "pressed"],
                                    ["subtleText", "window"], ["subtleText", "surface"],
                                    ["accentText", "accentFill"], ["accentText", "accentFillHover"]]) {
            const c = contrast(Theme[text], Theme[back])
            verify(c >= 4.5, text + " on " + back + ": " + c.toFixed(2))
        }
    }

    function test_button() {
        clicks.clear()
        button.forceActiveFocus(Qt.TabFocusReason)
        verify(button.visualFocus)
        keyClick(Qt.Key_Space)
        mouseClick(button)
        compare(clicks.count, 2)
        button.enabled = false
        mouseClick(button)
        compare(clicks.count, 2)
        button.enabled = true
    }
}
