import QtQuick
import QtTest

// The real window of Cutelicious Software, with a stand-in for the model.
TestCase {
    id: test
    name: "Software"
    when: windowShown

    Component {
        id: fake
        ListModel {
            property bool ready: true
            property int total: 1
            property string query
            property string category
            property var app: ({})
            property bool searching: false
            property bool fullAccess: false
            property string job
            property string jobAction: "install"
            property string jobName: "Some App With A Really Long Name"
            property var removals: Array.from({ length: 60 }, (_, i) => "some-package-" + i)
            property string error: "A long technical reason. ".repeat(20)
            property bool restartNeeded: true
            property string step: "downloading"
            property int percent: 40
            property bool canCancel: true
            property var calls: []
            function show(id) { calls.push("show " + id) }
            function close() { calls.push("close") }
            function install() { calls.push("install") }
            function remove() { calls.push("remove") }
            function confirm() { calls.push("confirm") }
            function cancel() { calls.push("cancel") }
            function dismiss() { calls.push("dismiss") }
            function launch() { calls.push("launch") }
            ListElement { appId: "a"; name: "A"; summary: "b"; iconSource: ""; installed: true; snap: true }
        }
    }
    readonly property var longApp: ({
        name: "Some App With A Really Long Name That Goes On", summary: "And a long summary. ".repeat(10), icon: "",
        package: "some-app", installed: true, canOpen: true, description: "<p>Text.</p>".repeat(40),
        homepage: "https://example.org", license: "Apache-2.0", developer: "Someone"
    })

    property var apps
    property var window

    function init() {
        apps = createTemporaryObject(fake, test)
        const component = Qt.createComponent("../software/Main.qml")
        compare(component.status, Component.Ready, component.errorString())
        window = createTemporaryObject(component, null, { apps: apps, width: 480, height: 400 })
        verify(waitForRendering(window.contentItem))
    }

    function cleanup() { // before the model, as in the app
        window.destroy()
        wait(0)
    }

    // Buttons outside of scrolling areas.
    function buttons(item = window.contentItem): var {
        let found = []
        for (const child of item.children) {
            if (!child.visible || child.contentY !== undefined)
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
        apps.app = longApp
        press("Open")
        press("Remove")
        press("Back")
        apps.job = "confirm"
        press("Remove and install")
        press("Cancel")
        apps.job = "working"
        press("Remove") // one job at a time
        press("Cancel")
        apps.job = "failed"
        press("Close")
        compare(apps.calls, ["launch", "remove", "close", "confirm", "cancel", "cancel", "dismiss"])
    }

    function test_search() {
        for (const key of "gimp")
            keyClick(key)
        compare(apps.query, "gimp")
        keyClick(Qt.Key_Escape)
        compare(apps.query, "")
    }

    function test_fits_data() {
        const rows = []
        for (const job of ["", "preparing", "confirm", "working", "done", "failed"])
            rows.push({ tag: "list " + job, job: job, app: {} }, { tag: "app " + job, job: job, app: longApp })
        rows.push({ tag: "without sandbox", job: "confirm", app: longApp, fullAccess: true })
        return rows
    }
    function test_fits(data) {
        apps.app = data.app
        apps.fullAccess = data.fullAccess ?? false
        if (apps.fullAccess)
            apps.removals = []
        apps.job = data.job
        wait(50)
        const bar = findChild(window, "jobBar")
        if (bar.visible)
            verify(bar.mapToItem(window.contentItem, 0, bar.height).y <= 376.5, "job bar is cut off")
        for (const b of buttons()) {
            const p = b.mapToItem(window.contentItem, 0, 0)
            verify(p.x >= 24 && p.x + b.width <= 456.5 && p.y >= 24 && p.y + b.height <= 376.5,
                   b.text + " at " + p.x + ", " + p.y)
        }
    }
}
