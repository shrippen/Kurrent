import QtQuick
import QtQuick.Controls
import QtTest
import org.kde.plasma.plasmoid
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/components"
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/cardaccess.js" as CardAccess

// A task row builds its reschedule menu when it is asked for, not with the row: about 30 rows
// are on screen, each carried a menu of five items it rarely opens.
Item {
    id: scene
    width: 500; height: 200

    QtObject {
        id: fakeController
        function setTaskCompleted(itemId, completed) { scene.completed.push(itemId) }
        function toggleTaskSelection(itemId, additive, range) { scene.toggled.push(itemId) }
    }
    property var completed: []
    property var toggled: []

    QtObject {
        id: fakeList
        property var selectedItemId: -1
        property bool multiSelectEnabled: false
    }

    Component {
        id: focusScene
        Column {
            property alias before: first
            property alias row: delegate
            property var expanded: []
            width: 500
            TextField { id: first }
            TaskDelegate {
                id: delegate
                width: 500
                controller: fakeController
                taskListRoot: fakeList
                model: ({ itemId: 7, uid: "t7", summary: "Call the bank", dueDate: new Date(2030, 2, 4),
                          completed: true, priority: 5, overdueDays: 0 })
                index: 0
                onRequestExpand: function(itemId) { parent.expanded.push(itemId) }
            }
        }
    }

    Component {
        id: rowScene
        TaskDelegate {
            width: 500
            controller: fakeController
            model: ({ itemId: 7, uid: "t7", summary: "Call the bank", dueDate: new Date(), completed: false })
            index: 0
        }
    }

    TestCase {
        name: "TaskDelegate"
        when: windowShown

        // The full editor writes every field it was given: what the row leaves out is lost on Save.
        function test_snapshotCarriesWhatTheEditorWrites() {
            const row = createTemporaryObject(rowScene, scene)
            row.model = { itemId: 7, uid: "t7", summary: "Call the bank", reminderMinutes: 15,
                          attendees: ["Ada"], geoUrl: "geo:1,2" }
            const task = row.taskSnapshot()
            compare(task.reminderMinutes, 15)
            compare(task.attendees, ["Ada"])
            compare(task.geoUrl, "geo:1,2")
        }

        function menus(item) {
            let n = 0
            for (let i = 0; i < item.data.length; i++) {
                if (item.data[i] instanceof Menu) {
                    n++
                }
            }
            return n
        }

        function test_rescheduleMenuBuiltOnDemand() {
            const row = createTemporaryObject(rowScene, scene)
            verify(row, "the row")
            compare(menus(row), 0, "no menu with the row")
            const before = row.Overlay.overlay.children.length
            row.openRescheduleMenu()
            tryVerify(() => row.Overlay.overlay.children.length > before, 2000, "the menu opens")
        }

        function test_screenReader() {
            const row = createTemporaryObject(focusScene, scene).row
            compare(row.Accessible.role, Accessible.ListItem)
            const name = row.Accessible.name
            for (const part of ["Call the bank", i18n("Completed"), i18n("Due") + " ",
                                i18n("Medium priority (%1)", 5)]) {
                verify(name.includes(part), "'" + part + "' in '" + name + "'")
            }
            verify(!name.includes(i18n("Overdue")), name)
        }

        function test_mouse() {
            const s = createTemporaryObject(focusScene, scene)
            fakeList.multiSelectEnabled = false
            waitForRendering(s.row)
            mouseClick(s.row, s.row.width / 2, 12)
            compare(s.expanded, [7], "a click opens the row")
            compare(fakeList.selectedItemId, 7)

            fakeList.multiSelectEnabled = true
            mouseClick(s.row, s.row.width / 2, 12, Qt.LeftButton, Qt.ControlModifier)
            compare(scene.toggled, [7], "Ctrl+click selects one more")
            compare(s.expanded, [7])
            fakeList.multiSelectEnabled = false
        }

        // Delete took the row the focus was left in, not the one just clicked.
        function test_clickTakesTheFocus() {
            const s = createTemporaryObject(focusScene, scene)
            const other = createTemporaryObject(rowScene, scene, { y: 100 })
            waitForRendering(s.row)
            other.forceActiveFocus()
            mouseClick(s.row, s.row.width / 2, 12)
            compare(CardAccess.cardOf(scene.Window.activeFocusItem), s.row)
            verify(!frameOf(s.row).shown, "no frame after a click")

            s.before.forceActiveFocus()
            keyClick(Qt.Key_Tab)
            verify(frameOf(s.row).shown, "a frame for the keyboard")
        }

        function frameOf(row) {
            for (const child of row.children) {
                if (child instanceof CardFocusFrame) {
                    return child
                }
            }
            fail("no frame")
        }

        function checkBoxOf(item) {
            if (item instanceof CheckBox) {
                return item
            }
            for (const child of item.children) {
                const found = checkBoxOf(child)
                if (found) {
                    return found
                }
            }
            return null
        }

        function test_completeNeedsModifier() {
            Plasmoid.configuration = { completeNeedsModifier: true }
            scene.completed = []
            const row = createTemporaryObject(rowScene, scene)
            waitForRendering(row)
            const check = checkBoxOf(row)

            mouseClick(check)
            compare(scene.completed, [])
            verify(!check.checked)
            mouseClick(check, check.width / 2, check.height / 2, Qt.LeftButton, Qt.ShiftModifier)
            compare(scene.completed, [7], "Shift+click")
            check.checked = false
            mouseClick(check, check.width / 2, check.height / 2, Qt.LeftButton, Qt.ControlModifier)
            compare(scene.completed, [7, 7], "Ctrl+click")

            check.checked = false
            check.forceActiveFocus(Qt.TabFocusReason)
            keyClick(Qt.Key_Space)
            compare(scene.completed, [7, 7], "Space alone")
            keyClick(Qt.Key_Space, Qt.ShiftModifier)
            compare(scene.completed, [7, 7, 7], "Shift+Space")
            scene.completed = []
            Plasmoid.configuration = {}
        }

        // The list reuses rows: after a refused click the box still has to follow its task.
        function test_refusedBoxFollowsTheTask() {
            Plasmoid.configuration = { completeNeedsModifier: true }
            const row = createTemporaryObject(rowScene, scene)
            waitForRendering(row)
            const check = checkBoxOf(row)
            mouseClick(check)
            row.model = { itemId: 8, uid: "t8", summary: "Pay rent", completed: true }
            verify(check.checked)
            Plasmoid.configuration = {}
        }

        function test_keyboard() {
            const s = createTemporaryObject(focusScene, scene)
            s.before.forceActiveFocus()
            keyClick(Qt.Key_Tab)
            verify(s.row.activeFocus, "Tab reaches the row")

            keyClick(Qt.Key_Return)
            compare(s.expanded, [7], "Enter does what a click does (inline)")
            keyClick(Qt.Key_Space)
            compare(scene.completed.length, 0, "Space on the row changes nothing")

            s.row.interactionsSuspended = true
            keyClick(Qt.Key_Return)
            compare(s.expanded, [7], "nothing behind the full editor")
        }
    }
}
