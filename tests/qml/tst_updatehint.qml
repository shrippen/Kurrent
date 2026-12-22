import QtQuick
import QtTest
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui"
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/components"

// The hint for a newer release, and when it may ask at all. Nothing here reaches the network:
// the checker gets a local address and its answers through receive().
Item {
    id: scene
    width: 600; height: 500

    readonly property string releaseUrl: "https://example.org/releases/1.1.0"

    component FakeSettings: QtObject {
        property bool updateCheck: true
        property string updateMemory: ""
    }
    component FakeController: QtObject {
        property bool demoMode: false
        property bool smokeTest: false
        property string screenshotDir: ""
        property int conflictItemId: -1

        // Like the real one: the value is stored and reaches every widget's configuration.
        function storeSetting(key, value) {
            if (!writesThrough) {
                stored = value
                return
            }
            desktopSettings[key] = value
            panelSettings[key] = value
        }
        property bool writesThrough: true
        property string stored: ""
    }

    FakeSettings { id: desktopSettings }
    FakeSettings { id: panelSettings }
    FakeController { id: fakeController }

    Component {
        id: hintComponent
        UpdateHint {
            width: 400
            controller: fakeController
            configuration: desktopSettings
            version: "1.0.0"
        }
    }

    Component {
        id: loaderComponent
        UpdateHintLoader { controller: fakeController }
    }

    Component {
        id: markerComponent
        BuildMarker {}
    }

    TestCase {
        name: "UpdateHint"
        when: windowShown

        function initTestCase() {
            UpdateChecker.url = "http://127.0.0.1:9/versions.json"
        }

        function init() {
            fakeController.demoMode = false
            fakeController.smokeTest = false
            fakeController.screenshotDir = ""
            fakeController.writesThrough = true
            // A fresh answer for this version: the checker has no reason to ask.
            const memory = JSON.stringify({ at: Date.now(), from: "1.0.0", latest: null })
            for (const settings of [desktopSettings, panelSettings]) {
                settings.updateCheck = true
                settings.updateMemory = memory
            }
        }

        function answer(version, url) {
            UpdateChecker.receive(JSON.stringify(
                { format: 1, projects: { kurrent: { version: version, url: url } } }))
        }

        function test_newerShown() {
            const hint = createTemporaryObject(hintComponent, scene)
            answer("1.1.0", scene.releaseUrl)
            verify(hint.shown)
            verify(hint.visible)
            compare(hint.text, i18n("Version %1 is available.", "1.1.0"))
            compare(String(hint.link.url), scene.releaseUrl)
            verify(desktopSettings.updateMemory.indexOf("1.1.0") >= 0, "the answer is persisted")
        }

        function test_sameOrOlderNotShown_data() {
            return [{ tag: "same", version: "1.0.0" }, { tag: "older", version: "0.9.0" }]
        }

        function test_sameOrOlderNotShown(data) {
            const hint = createTemporaryObject(hintComponent, scene)
            answer(data.version, scene.releaseUrl)
            verify(!hint.shown)
        }

        function test_onlyHttpsLinks() {
            const hint = createTemporaryObject(hintComponent, scene)
            answer("1.1.0", "http://example.org/")
            verify(!hint.shown)
            compare(String(hint.link.url), "")
        }

        // Writing the configuration would reset the other settings: the controller stores.
        function test_leavesStoringToController() {
            createTemporaryObject(hintComponent, scene)
            const before = desktopSettings.updateMemory
            fakeController.writesThrough = false
            answer("1.1.0", scene.releaseUrl)
            compare(desktopSettings.updateMemory, before)
            verify(fakeController.stored.indexOf("1.1.0") >= 0)
        }

        // Desktop and panel widget: one checker, and a dismissal reaches both settings.
        function test_dismissedForBothWidgets() {
            const desktop = createTemporaryObject(hintComponent, scene)
            const panel = createTemporaryObject(hintComponent, scene, { configuration: panelSettings })
            answer("1.1.0", scene.releaseUrl)
            verify(desktop.shown && panel.shown)
            desktop.dismissed()
            verify(!desktop.shown && !panel.shown)
            compare(JSON.parse(desktopSettings.updateMemory).dismissed, "1.1.0")
            compare(JSON.parse(panelSettings.updateMemory).dismissed, "1.1.0")
            answer("1.1.0", scene.releaseUrl)
            verify(!desktop.shown, "stays dismissed")
            answer("1.2.0", scene.releaseUrl)
            verify(desktop.shown, "the next version shows again")
        }

        // At most one request a day reaches the server, also when it answers with an error.
        function test_failedTry_data() {
            return [{ tag: "server error", status: 503, counts: true }, { tag: "no network", status: 0, counts: false }]
        }

        function test_failedTry(data) {
            createTemporaryObject(hintComponent, scene)
            const day = 24 * 60 * 60 * 1000
            UpdateChecker.memory = JSON.stringify({ at: Date.now() - 2 * day, from: "1.0.0", latest: null, dismissed: "0.9.0" })
            UpdateChecker._request = { status: data.status }
            UpdateChecker._request = null
            const saved = JSON.parse(UpdateChecker.memory)
            compare(Date.now() - saved.at < day, data.counts)
            compare(saved.dismissed, "0.9.0")
        }

        function test_neverAsks_data() {
            return [{ tag: "setting off" }, { tag: "demo" }, { tag: "smoke test" }, { tag: "screenshots" }]
        }

        function test_neverAsks(data) {
            desktopSettings.updateCheck = data.tag !== "setting off"
            fakeController.demoMode = data.tag === "demo"
            fakeController.smokeTest = data.tag === "smoke test"
            fakeController.screenshotDir = data.tag === "screenshots" ? "/nowhere" : ""
            const hint = createTemporaryObject(hintComponent, scene)
            answer("1.1.0", scene.releaseUrl)
            verify(!UpdateChecker.enabled)
            verify(!hint.shown)
        }

        // The source tree and the Store package have no marker: nothing is loaded.
        function test_noMarkerLoadsNothing() {
            const loader = createTemporaryObject(loaderComponent, scene)
            verify(!loader.active)
            compare(loader.item, null)
        }

        function test_markerDecides_data() {
            return [{ tag: "on", file: "MarkerOn.qml", on: true },
                    { tag: "off", file: "MarkerOff.qml", on: false },
                    { tag: "missing", file: "Missing.qml", on: false }]
        }

        function test_markerDecides(data) {
            const marker = createTemporaryObject(markerComponent, scene,
                                                 { source: Qt.resolvedUrl("data/" + data.file) })
            compare(marker.updateCheck, data.on)
        }
    }
}
