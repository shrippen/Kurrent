import QtQuick
import QtQuick.Controls
import QtTest
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/components"

// E, X, T and Delete act on the task the keyboard is on, never on another one: the row or card
// with the focus frame, also with the focus on a button in it; without one, the row clicked last,
// and only while the list is on screen.
Item {
    id: scene
    width: 400; height: 300

    property var log: []

    QtObject {
        id: fakeController
        function setTaskCompleted(itemId, completed) { scene.log.push("done " + itemId) }
        function rescheduleTask(itemId, when) { scene.log.push(when + " " + itemId) }
    }
    QtObject {
        id: fakeHost
        function openFullEditor(task) { scene.log.push("edit " + task.itemId) }
    }
    Item {
        id: fakeList
        property var selectedItemId: 7
        function requestDelete(itemId) { scene.log.push("delete " + itemId) }
        function openSelectedFullEditor() { scene.log.push("edit selected " + selectedItemId) }
    }

    component Card: FocusScope {
        property var task: null
        property alias inner: button
        width: 100; height: 40
        function activate() {}
        Button { id: button; focus: false }
    }
    Card { id: cardA; task: ({ itemId: 1 }) }
    Card { id: cardB; y: 50; task: ({ itemId: 2 }) }
    Button { id: outside; y: 100 }

    TaskShortcuts {
        id: shortcuts
        controller: fakeController
        host: fakeHost
        taskList: fakeList
    }

    TestCase {
        name: "TaskShortcuts"
        when: windowShown

        function init() {
            scene.log = []
            fakeList.visible = true
            shortcuts.suspended = false
            outside.forceActiveFocus()
        }

        function pressAll() {
            for (const key of [Qt.Key_E, Qt.Key_X, Qt.Key_T, Qt.Key_Delete]) {
                keyClick(key)
            }
            return scene.log
        }

        function test_focusedCard() {
            fakeList.visible = false
            cardB.forceActiveFocus()
            compare(pressAll(), ["edit 2", "done 2", "tomorrow 2", "delete 2"])
        }

        function test_buttonInCard() {
            cardA.inner.forceActiveFocus()
            compare(pressAll(), ["edit 1", "done 1", "tomorrow 1", "delete 1"])
        }

        function test_clickedRow() {
            compare(pressAll(), ["edit selected 7", "done 7", "tomorrow 7", "delete 7"])
        }

        function test_hiddenListIsNoTarget() {
            fakeList.visible = false
            compare(pressAll(), [], "the list's row is not on screen")
        }

        function test_notBehindTheEditor() {
            cardA.forceActiveFocus()
            shortcuts.suspended = true
            compare(pressAll(), [])
        }
    }
}
