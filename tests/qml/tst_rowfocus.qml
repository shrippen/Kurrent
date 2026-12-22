import QtQuick
import QtQuick.Controls
import QtTest
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui"
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/components"

// A key moves or removes the row it acts on. The next key must not reach the row the ListView
// would make current instead: Delete, Delete, Delete took three tasks, two of them never touched.
Item {
    id: scene
    width: 500; height: 400

    property var log: []

    QtObject {
        id: fakeController
        property string mainPaneMode: Design.viewModeList
        function deleteTask(itemId) {
            scene.log.push("delete " + itemId)
            scene.cards = scene.cards.filter(card => card.itemId !== itemId)
        }
        function rescheduleTask(itemId, when) {
            scene.log.push(when + " " + itemId)
            const at = scene.rowOf(itemId)
            const entry = { itemId: itemId, summary: "Task " + itemId }
            rows.remove(at)
            rows.append(entry)
        }
        function setTaskCompleted(itemId) { scene.log.push("done " + itemId) }
        function toggleTaskSelection() {}
    }

    function rowOf(itemId) {
        for (let i = 0; i < rows.count; ++i) {
            if (rows.get(i).itemId === itemId) {
                return i
            }
        }
        return -1
    }

    ListModel { id: rows }
    property var cards: [] // the board and the Agenda get a new array with every change

    Item {
        id: host
        anchors.fill: parent
        property var selectedItemId: -1
        property bool multiSelectEnabled: false
        function openFullEditor(task) { scene.log.push("edit " + task.itemId) }
        function openRow(itemId) { scene.log.push("edit row " + itemId) }
        function requestDelete(itemId) {
            scene.log.push("delete " + itemId)
            const at = scene.rowOf(itemId)
            if (at >= 0) {
                rows.remove(at)
            }
        }

        CardListView {
            id: list
            width: 500; height: 300
            reuseItems: true
            model: rows
            onRowFocused: itemId => host.selectedItemId = itemId
            delegate: TaskDelegate {
                width: 500
                controller: fakeController
                taskListRoot: host
                onRequestExpand: itemId => host.selectedItemId = itemId
            }
        }
        Button { id: other; y: 320 }
        Popup {
            id: popup
            property Item returnTo: null
            focus: true
            onOpened: field.forceActiveFocus()
            onClosed: returnTo.forceActiveFocus() // as the palette does, after Qt
            TextField { id: field }
        }
        CardListView {
            id: suggestions
            anchors.fill: parent
            visible: false
            model: scene.cards
            delegate: AgendaTaskRow {
                required property var modelData
                width: 500
                controller: fakeController
                task: modelData
            }
        }
    }

    // In the Agenda the task list is not on screen.
    Item {
        id: hiddenList
        visible: false
        function requestDelete(itemId) { fakeController.deleteTask(itemId) }
    }
    TaskShortcuts {
        id: shortcuts
        controller: fakeController
        host: host
        taskList: suggestions.visible ? hiddenList : host
    }

    // Its own list: one that ever held more rows has others waiting for the next task.
    ListModel { id: fewRows }
    Component {
        id: shortList
        CardListView {
            width: 500; height: 300
            reuseItems: true
            model: fewRows
            delegate: TaskDelegate {
                width: 500
                controller: fakeController
            }
        }
    }

    TestCase {
        name: "RowFocus"
        when: windowShown

        function init() {
            other.forceActiveFocus()
            host.selectedItemId = -1
            rows.clear()
            for (let i = 1; i <= 6; ++i) {
                rows.append({ itemId: i, summary: "Task " + i })
            }
            waitForRendering(list)
            scene.log = []
        }

        function click(itemId) {
            const row = list.itemAtIndex(rowOf(itemId))
            mouseClick(row, row.width / 2, row.height / 2)
            compare(scene.log, [])
        }

        // Every key takes a moment, as the list settles in between.
        function press(keys) {
            for (const key of keys) {
                keyClick(key)
                waitForRendering(list, 50)
            }
            return scene.log
        }

        function test_movedRow_data() {
            return [{ tag: "first", id: 1 }, { tag: "middle", id: 3 }]
        }
        function test_movedRow(data) {
            click(data.id)
            compare(press([Qt.Key_T, Qt.Key_Delete]), ["tomorrow " + data.id, "delete " + data.id])
        }

        function test_deleteTakesOneTask() {
            click(3)
            press([Qt.Key_Delete, Qt.Key_Delete, Qt.Key_Delete])
            compare(rows.count, 5)
            compare(rowOf(3), -1)
        }

        function test_newArrayChoosesNoCard() {
            scene.cards = [1, 2, 3, 4].map(id => ({ itemId: id, summary: "Task " + id }))
            suggestions.visible = true
            waitForRendering(suggestions)
            suggestions.itemAtIndex(2).forceActiveFocus(Qt.TabFocusReason)
            press([Qt.Key_Delete, Qt.Key_Delete, Qt.Key_X])
            suggestions.visible = false
            press([Qt.Key_Delete]) // the task list is back, and no row of it was chosen
            compare(scene.log, ["delete 3"])
        }

        // Reached with Tab after a click elsewhere: the keys stay with the row that had the focus.
        function test_rowReachedByTab() {
            click(1)
            list.itemAtIndex(rowOf(4)).forceActiveFocus(Qt.TabFocusReason)
            compare(press([Qt.Key_T, Qt.Key_E, Qt.Key_Delete]), ["tomorrow 4", "edit row 4", "delete 4"])
        }

        // A dialog, the palette or the editor takes the focus and may not give it back to the row.
        function test_dialogKeepsTheRow() {
            click(1)
            list.itemAtIndex(rowOf(4)).forceActiveFocus(Qt.TabFocusReason)
            press([Qt.Key_T])
            other.forceActiveFocus()
            press([Qt.Key_T])
            list.forceActiveFocus()
            compare(press([Qt.Key_Delete]), ["tomorrow 4", "tomorrow 4", "delete 4"])
        }

        // The focus on a button in the row counts as the row.
        function test_buttonInMovedRow() {
            const row = list.itemAtIndex(rowOf(3))
            const button = focusable(row)
            verify(button, "a button in the row")
            button.forceActiveFocus(Qt.TabFocusReason)
            compare(press([Qt.Key_T, Qt.Key_T, Qt.Key_Delete]), ["tomorrow 3", "tomorrow 3", "delete 3"])
        }
        // The row of a finished task serves another one after a change of view, its check box too.
        function test_buttonInReusedRow() {
            focusable(list.itemAtIndex(rowOf(2))).forceActiveFocus(Qt.MouseFocusReason)
            rows.remove(rowOf(2))
            waitForRendering(list, 50)
            rows.clear()
            for (let i = 11; i <= 16; ++i) {
                rows.append({ itemId: i, summary: "Task " + i })
            }
            waitForRendering(list, 50)
            compare(press([Qt.Key_X, Qt.Key_Delete]), ["done 2", "delete 2"])
            compare(rows.count, 6)
        }
        // A popup gives the focus back to the row it came from. By then that row may show another task;
        // more rows than the list keeps ready, or none is used again.
        function test_returnToReusedRow() {
            for (let i = 7; i <= 40; ++i) {
                rows.append({ itemId: i, summary: "Task " + i })
            }
            waitForRendering(list, 50)
            click(4)
            const row = list.itemAtIndex(rowOf(4))
            popup.returnTo = row
            popup.open()
            tryCompare(field, "activeFocus", true)
            rows.remove(rowOf(4))
            waitForRendering(list, 50)
            verify(row.task.itemId !== 4, "the row is used again")
            popup.close()
            tryCompare(popup, "visible", false)
            wait(0)
            compare(press([Qt.Key_X, Qt.Key_T, Qt.Key_Delete]), [])

            row.forceActiveFocus(Qt.TabFocusReason)
            compare(press([Qt.Key_X]), ["done " + row.task.itemId])
        }
        // In a short list the row waits unused when the popup closes, and gets a task later.
        function test_returnToWaitingRow() {
            for (let i = 1; i <= 5; ++i) {
                fewRows.append({ itemId: i, summary: "Task " + i })
            }
            const few = createTemporaryObject(shortList, host)
            waitForRendering(few)
            const row = few.itemAtIndex(3)
            row.forceActiveFocus(Qt.TabFocusReason)
            popup.returnTo = row
            popup.open()
            tryCompare(field, "activeFocus", true)
            fewRows.remove(3)
            waitForRendering(few, 50)
            popup.close()
            tryCompare(popup, "visible", false)
            wait(0)
            fewRows.append({ itemId: 50, summary: "Task 50" })
            waitForRendering(few, 50)
            compare(few.itemAtIndex(4), row, "the row is used again")
            verify(!row.activeFocus, "without the focus")
            few.destroy()
            fewRows.clear()
        }

        // Opened again, a popup would give the focus back to that waiting row, which by then may have
        // a task.
        function test_waitingRowIsNoWayBack() {
            for (let i = 1; i <= 5; ++i) {
                fewRows.append({ itemId: i, summary: "Task " + i })
            }
            const few = createTemporaryObject(shortList, host)
            waitForRendering(few)
            const row = few.itemAtIndex(3)
            row.forceActiveFocus(Qt.TabFocusReason)
            popup.returnTo = row
            popup.open()
            tryCompare(field, "activeFocus", true)
            fewRows.remove(3)
            waitForRendering(few, 50)
            popup.close()
            tryCompare(popup, "visible", false)
            wait(0)

            popup.returnTo = scene.Window.activeFocusItem || few
            popup.open()
            tryCompare(field, "activeFocus", true)
            fewRows.append({ itemId: 50, summary: "Task 50" })
            waitForRendering(few, 50)
            compare(few.itemAtIndex(4), row, "the row is used again")
            popup.close()
            tryCompare(popup, "visible", false)
            wait(0)
            verify(!row.activeFocus, "without the focus")
        }
        function focusable(item) {
            for (const child of item.children) {
                const found = child.activeFocusOnTab ? child : focusable(child)
                if (found) {
                    return found
                }
            }
            return null
        }

        // Opened and closed again, the palette gives the focus back to the list.
        function test_lookIntoThePalette() {
            click(1)
            list.itemAtIndex(rowOf(4)).forceActiveFocus(Qt.TabFocusReason)
            press([Qt.Key_T])
            shortcuts.suspended = true
            other.forceActiveFocus()
            other.focus = false
            shortcuts.suspended = false
            list.forceActiveFocus()
            compare(press([Qt.Key_Delete]), ["tomorrow 4", "delete 4"])
        }
    }
}
