import QtQuick
import QtTest

// Clicks through the real window, with a stand-in for the model.
TestCase {
    id: test
    name: "Window"
    when: windowShown

    Component {
        id: fake
        ListModel {
            property string state: "available"
            property int available: 1
            property int security: 0
            property int installed: 1
            property int percent: -1
            property string downloadSize
            property string error
            property string step: "starting"
            property string packageName
            property bool canCancel: false
            property bool restartNeeded: false
            property var removals: []
            property var calls: []
            function check(refresh) { calls.push("check") }
            function install() { calls.push("install") }
            function confirm() { calls.push("confirm") }
            function cancel() { calls.push("cancel") }
            ListElement { name: "a"; version: "1"; summary: "b"; size: ""; kind: "other" }
        }
    }

    property var updates
    property var window

    function init() {
        updates = createTemporaryObject(fake, test)
        const component = Qt.createComponent("../app/Main.qml")
        compare(component.status, Component.Ready, component.errorString())
        window = createTemporaryObject(component, null, { updates: updates, width: 480, height: 400 })
        verify(waitForRendering(window.contentItem))
    }

    function buttons(item = window.contentItem): var {
        let found = []
        for (const child of item.children) {
            if (!child.visible)
                continue
            if (child.primary !== undefined && child.text !== undefined)
                found.push(child)
            else
                found = found.concat(buttons(child))
        }
        return found
    }
    function press(text) {
        const button = buttons().find(b => b.text === text)
        verify(button, "no button " + text)
        wait(50)
        mouseClick(button)
    }

    function test_buttons() {
        press("Install updates")
        press("Check again")
        updates.state = "confirm"
        press("Cancel")
        press("Remove and install")
        updates.state = "installing"
        press("Cancel") // disabled, does nothing
        updates.canCancel = true
        press("Cancel")
        updates.state = "installfailed"
        press("Check again")
        compare(updates.calls, ["install", "check", "cancel", "confirm", "cancel", "check"])
    }

    function test_onlyHeldBack() {
        updates.available = 0
        verify(!buttons().some(b => b.text === "Install updates"))
    }

    // Everything has to fit into the smallest window, also with long texts.
    function test_fits_data() {
        return ["available", "checking", "current", "failed", "preparing", "confirm",
                "installing", "installed", "installfailed"].map(s => ({ tag: s }))
    }
    function test_fits(data) {
        updates.removals = Array.from({ length: 60 }, (_, i) => "some-package-" + i)
        updates.error = "A long technical reason. ".repeat(40)
        updates.percent = 50
        updates.packageName = "x".repeat(200)
        updates.restartNeeded = true
        updates.state = data.tag
        wait(50)
        for (const b of buttons()) {
            const p = b.mapToItem(window.contentItem, 0, 0)
            verify(p.x >= 24 && p.x + b.width <= 456.5 && p.y >= 24 && p.y + b.height <= 376.5,
                   b.text + " at " + p.x + ", " + p.y)
        }
        verify(buttons().filter(b => b.primary).length <= 1)
    }
}
