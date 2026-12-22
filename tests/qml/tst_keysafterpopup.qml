import QtQuick
import QtQuick.Controls
import QtTest
import org.kde.plasma.plasmoid
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui"
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/components"

// The palette and the question before deleting take the focus and give it back in their own order.
// The keys still belong to the row reached with Tab, not to the one clicked before.
Item {
    id: scene
    width: 700; height: 500

    property var log: []
    property var matches: []

    QtObject {
        id: fake
        property string mainPaneMode: Design.viewModeList
        signal sidebarCountsChanged()
        function parseQuickAdd(text) { return { summary: text, labels: [], hasDue: false, priority: 0 } }
        function suggestQuickAdd() { return { items: [] } }
        function writableProjects() { return [] }
        function newTaskTarget() { return { ask: false, collectionId: 10 } }
        function paletteMatches() { return { tasks: scene.matches, exists: false } }
        function toggleTaskSelection() {}
        function setTaskCompleted(itemId) {
            scene.log.push("done " + itemId)
            if (palette.visible) {
                scene.matches = []
                rows.remove(3)
            }
        }
        function deleteTask(itemId) { scene.log.push("delete " + itemId) }
        function rescheduleTask(itemId, when) {
            scene.log.push(when + " " + itemId)
            for (let i = 0; i < rows.count; ++i) {
                if (rows.get(i).itemId === itemId) {
                    rows.remove(i)
                    rows.append({ itemId: itemId, summary: "Task " + itemId })
                    return
                }
            }
        }
    }

    ListModel { id: rows }

    Item {
        id: host
        anchors.fill: parent
        property bool inspectorActive: false
        property bool multiSelectEnabled: false
        property var selectedItemId: -1
        function openRow(itemId) { scene.log.push("edit " + itemId) }
        function requestDelete(itemId) { confirm.request(itemId) }

        CardListView {
            id: list
            width: 500; height: 300
            reuseItems: true
            model: rows
            onRowFocused: itemId => host.selectedItemId = itemId
            delegate: TaskDelegate {
                width: 500
                controller: fake
                taskListRoot: host
            }
        }
    }

    TaskPalette { id: palette; host: host; controller: fake }
    ConfirmDelete { id: confirm; controller: fake }
    TaskShortcuts {
        controller: fake
        host: host
        taskList: host
        suspended: palette.visible
    }

    TestCase {
        name: "KeysAfterPopup"
        when: windowShown

        function init() {
            rows.clear()
            for (let i = 1; i <= 40; ++i) { // more than the list keeps ready
                rows.append({ itemId: i, summary: "Task " + i })
            }
            list.positionViewAtBeginning()
            waitForRendering(list)
            Plasmoid.configuration.confirmDelete = false
            const clicked = list.itemAtIndex(0)
            mouseClick(clicked, clicked.width / 2, clicked.height / 2)
            list.itemAtIndex(3).forceActiveFocus(Qt.TabFocusReason)
            scene.log = []
        }

        function press(key) {
            keyClick(key)
            waitForRendering(list, 50)
        }

        function look() {
            palette.open()
            tryCompare(palette, "opened", true)
            keyClick(Qt.Key_Escape)
            tryCompare(palette, "visible", false)
        }

        function test_paletteFirst() {
            look()
            press(Qt.Key_T)
            press(Qt.Key_Delete)
            compare(scene.log, ["tomorrow 4", "delete 4"])
        }

        function test_paletteAfterMove() {
            press(Qt.Key_T)
            look()
            press(Qt.Key_X)
            compare(scene.log, ["tomorrow 4", "done 4"])
        }

        // Done in the palette: its row shows another task when the focus comes back.
        function test_doneInThePalette() {
            scene.matches = [{ itemId: 4, summary: "Task 4", completed: false }]
            palette.open()
            tryCompare(palette, "opened", true)
            keyClick(Qt.Key_4)
            wait(300)
            keyClick(Qt.Key_Down)
            keyClick(Qt.Key_X)
            compare(scene.log, ["done 4"])
            waitForRendering(list, 50)
            keyClick(Qt.Key_Escape)
            tryCompare(palette, "visible", false)
            press(Qt.Key_Delete)
            press(Qt.Key_X)
            compare(scene.log, ["done 4"])
        }

        function test_questionBeforeDelete() {
            Plasmoid.configuration.confirmDelete = true
            press(Qt.Key_T)
            press(Qt.Key_Delete)
            tryCompare(confirm, "opened", true)
            confirm.accept()
            tryCompare(confirm, "visible", false)
            press(Qt.Key_X)
            compare(scene.log, ["tomorrow 4", "delete 4", "done 4"])
        }
    }
}
