import QtQuick
import QtTest
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/components"

// The first-run card: shown only without any task list, and its buttons call the controller.
// The fake controller never starts an app.
Item {
    id: scene
    width: 600; height: 500

    QtObject {
        id: lists
        property int count: 0
    }

    QtObject {
        id: fake
        property string emptyKind: "no-collections"
        property var collectionModel: lists
        property string app: "Merkuro"
        property int launched: 0
        property int refreshed: 0
        function taskAppName() { return app }
        function launchTaskApp() { launched++; return true }
        function refresh() { refreshed++ }
        property var stored: []
        function storeSetting(key, value) { stored.push([key, value]) }
    }

    Component {
        id: cards
        FirstRunCard {
            anchors.fill: parent
            controller: fake
        }
    }

    TestCase {
        name: "FirstRun"
        when: windowShown

        function init() {
            fake.emptyKind = "no-collections"
            fake.app = "Merkuro"
            fake.launched = 0
            fake.refreshed = 0
            lists.count = 0
        }

        function card() {
            return createTemporaryObject(cards, scene)
        }

        function part(item, name) {
            const found = findChild(item, name)
            verify(found !== null, name)
            return found
        }

        function test_stateDecides_data() {
            return [
                { tag: "no lists", kind: "no-collections", count: 0, shown: true },
                { tag: "loading", kind: "loading", count: 0, shown: false },
                { tag: "Akonadi down", kind: "offline", count: 0, shown: false },
                { tag: "lists hidden in the settings", kind: "empty", count: 2, shown: false },
                { tag: "lists cached, state not yet updated", kind: "no-collections", count: 2, shown: false },
                { tag: "tasks shown", kind: "", count: 2, shown: false }
            ]
        }

        function test_stateDecides(data) {
            fake.emptyKind = data.kind
            lists.count = data.count
            compare(card().visible, data.shown)
        }

        // The smallest desktop widget: everything can be scrolled to.
        function test_lowWidgetScrolls() {
            fake.app = ""
            scene.width = 216
            scene.height = 136
            const item = card()
            const view = part(item, "scroller")
            const button = part(item, "checkAgainButton")
            waitForRendering(item)
            verify(part(item, "noAppHint").mapToItem(view.contentItem, 0, 0).y > 0)
            const bottom = button.mapToItem(view.contentItem, 0, button.height).y
            verify(bottom > view.height, "needs scrolling: " + bottom)
            verify(bottom <= view.contentHeight, bottom + " of " + view.contentHeight)

            // Tab may not leave the keyboard on a button nobody sees.
            button.forceActiveFocus(Qt.TabFocusReason)
            const y = button.mapToItem(view, 0, 0).y
            verify(y >= 0 && y + button.height <= view.height, "focused at " + y)
            scene.width = 600
            scene.height = 500
        }

        function test_goesWhenAListAppears() {
            const item = card()
            verify(item.visible)
            lists.count = 1
            verify(!item.visible)
        }

        function test_buttonsCallTheController() {
            const item = card()
            const open = part(item, "openAppButton")
            verify(open.visible)
            compare(open.text, i18n("Open %1", "Merkuro"))
            verify(!part(item, "noAppHint").visible)
            mouseClick(open)
            compare(fake.launched, 1)
            mouseClick(part(item, "checkAgainButton"))
            compare(fake.refreshed, 1)
        }

        function test_keyboard() {
            const item = card()
            const open = part(item, "openAppButton")
            open.forceActiveFocus(Qt.TabFocusReason)
            keyClick(Qt.Key_Space)
            compare(fake.launched, 1)
            keyClick(Qt.Key_Tab)
            verify(part(item, "checkAgainButton").activeFocus)
        }

        function test_layoutChoice() {
            const item = card()
            verify(part(item, "classicLayoutButton").current)
            verify(!part(item, "focusLayoutButton").current)
            const view = part(item, "scroller")
            view.contentY = Math.max(0, view.contentHeight - view.height)
            mouseClick(part(item, "focusLayoutButton"))
            compare(fake.stored, [["layout", "focus"]])
            item.layoutId = "focus"
            verify(part(item, "focusLayoutButton").current)
        }

        function test_noAppNoDeadButton() {
            fake.app = ""
            const item = card()
            verify(!part(item, "openAppButton").visible)
            verify(part(item, "noAppHint").visible)
            verify(part(item, "checkAgainButton").visible)
        }
    }
}
