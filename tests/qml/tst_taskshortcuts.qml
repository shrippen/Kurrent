import QtQuick
import QtQuick.Controls
import QtTest
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui"
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/components"
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/cardaccess.js" as CardAccess

// E, X, T and Delete act on the task the keyboard is on, never on another one: the row or card
// with the focus frame, also with the focus on a button in it; without one, the row clicked last,
// and only while the list is on screen.
Item {
    id: scene
    width: 400; height: 300

    property var log: []

    QtObject {
        id: fakeController
        property string mainPaneMode: Design.viewModeList
        function setTaskCompleted(itemId, completed) { scene.log.push("done " + itemId) }
        function rescheduleTask(itemId, when) { scene.log.push(when + " " + itemId) }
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
    // One widget.
    Item {
        id: fakeHost
        function openFullEditor(task) { scene.log.push("edit " + task.itemId) }
        Card { id: cardA; task: ({ itemId: 1 }) }
        Card { id: cardB; y: 50; task: ({ itemId: 2 }) }
        Button { id: field; y: 100 }
        Item {
            id: view
            y: 150; width: 100; height: 40
            Card { id: inView; task: ({ itemId: 3 }) }
        }
    }
    // The desktop puts every widget and the folder view into one window.
    Item {
        id: otherWidget
        x: 200
        function openFullEditor(task) { scene.log.push("other edit " + task.itemId) }
        Card { id: otherCard; task: ({ itemId: 4 }) }
    }
    Button { id: folderView; x: 200; y: 100 }
    TaskShortcuts {
        controller: fakeController
        host: otherWidget
    }
    Shortcut {
        id: agendaKey
        sequence: "T"
        enabled: false
        onActivated: scene.log.push("agenda T")
    }

    TaskShortcuts {
        id: shortcuts
        controller: fakeController
        host: fakeHost
        taskList: fakeList
    }

    SignalSpy {
        id: leaving
        target: shortcuts
        signalName: "leaving"
    }

    TestCase {
        name: "TaskShortcuts"
        when: windowShown

        function init() {
            scene.log = []
            fakeList.visible = true
            shortcuts.suspended = false
            field.forceActiveFocus()
        }

        // A held key would go on to the row that moves up. The view learns which task leaves.
        function test_heldKeyActsOnce() {
            for (const child of shortcuts.resources) {
                verify(!child.autoRepeat, child.sequence)
            }
            leaving.clear()
            cardA.forceActiveFocus()
            pressAll()
            compare(leaving.count, 2)
            compare(leaving.signalArguments[0][0], 1)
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

        // Both widgets took the card for theirs; two shortcuts on one key trigger neither.
        function test_twoWidgetsInOneWindow() {
            cardA.forceActiveFocus()
            compare(pressAll(), ["edit 1", "done 1", "tomorrow 1", "delete 1"])
            scene.log = []
            otherCard.forceActiveFocus()
            keyClick(Qt.Key_X)
            compare(scene.log, ["done 4"])
        }

        // Delete in the folder view is about a file.
        function test_focusElsewhereIsNoTarget() {
            folderView.forceActiveFocus()
            compare(pressAll(), [])
        }

        function test_hiddenListIsNoTarget() {
            fakeList.visible = false
            compare(pressAll(), [], "the list's row is not on screen")
        }

        // A clicked row keeps the focus when its view is switched away: Delete took a task out of sight.
        function test_hiddenCardIsNoTarget() {
            fakeList.visible = false
            view.visible = true
            inView.forceActiveFocus()
            view.visible = false
            compare(CardAccess.cardOf(scene.Window.activeFocusItem), inView)
            compare(pressAll(), [])
        }

        // The Agenda has its own T (day view); two shortcuts on one key trigger neither.
        function test_agendaKeepsItsKey() {
            agendaKey.enabled = true
            fakeController.mainPaneMode = Design.viewModeCalendar
            fakeList.visible = false
            cardA.forceActiveFocus()
            compare(pressAll(), ["edit 1", "done 1", "agenda T", "delete 1"])
            agendaKey.enabled = false
            fakeController.mainPaneMode = Design.viewModeList
        }

        // The Focus layout stands in for the list, also when the Agenda was the last view.
        function test_focusLayoutHasNoAgenda() {
            fakeController.mainPaneMode = Design.viewModeCalendar
            cardA.forceActiveFocus()
            compare(pressAll(), ["edit 1", "done 1", "tomorrow 1", "delete 1"])
            fakeController.mainPaneMode = Design.viewModeList
        }

        function test_notBehindTheEditor() {
            cardA.forceActiveFocus()
            shortcuts.suspended = true
            compare(pressAll(), [])
        }
    }
}
