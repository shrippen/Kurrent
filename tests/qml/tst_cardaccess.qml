import QtQuick
import QtQuick.Controls
import QtTest
import io.github.shrippen.Kurrent
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/components"

// Task cards work without a mouse and are announced by a screen reader: a role and a name,
// Tab reaches them, Enter does what a click does, and a frame shows where the keyboard is.
Item {
    id: scene
    width: 500; height: 400

    TaskController { id: stubController }

    QtObject {
        id: host
        property bool inspectorActive: false
        property var inspectedItemId: -1
        property var draggingTask: null
        property var inspected: []
        property var edited: []
        function inspectTask(itemId) { inspected.push(itemId) }
        function openFullEditor(task) { edited.push(task.itemId) }
    }
    // The cards type their drag host as an Item; it forwards to `host`.
    Item {
        id: proxy
        property bool inspectorActive: host.inspectorActive
        property var inspectedItemId: -1
        property var draggingTask: null
        function inspectTask(itemId) { host.inspectTask(itemId) }
        function openFullEditor(task) { host.openFullEditor(task) }
    }

    readonly property var task: ({ itemId: 7, uid: "t7", summary: "Call the bank", dueDate: new Date(2030, 2, 4),
                                   completed: false, priority: 1, overdueDays: 2, categories: [] })

    Component {
        id: kanbanScene
        Column {
            property alias before: first
            property alias card: kanban
            property var opened: []
            width: 300
            TextField { id: first }
            KanbanCard {
                id: kanban
                controller: stubController
                task: scene.task
                dragHost: proxy
                onRequestFullEditor: function(taskObj) { parent.opened.push(taskObj.itemId) }
            }
        }
    }

    Component {
        id: agendaCardScene
        Column {
            property alias before: first
            property alias card: agenda
            width: 300
            TextField { id: first }
            AgendaCard {
                id: agenda
                width: 200
                controller: stubController
                task: scene.task
                dragHost: proxy
            }
        }
    }

    Component {
        id: agendaRowScene
        Column {
            property alias before: first
            property alias card: agenda
            width: 300
            TextField { id: first }
            AgendaTaskRow {
                id: agenda
                width: 300
                controller: stubController
                task: scene.task
                dragHost: proxy
                meta: "09:00–10:00"
            }
        }
    }

    Component {
        id: timelineScene
        Column {
            property alias before: first
            property alias timeline: grid
            property var clicked: []
            width: 400
            TextField { id: first }
            AgendaTimeline {
                id: grid
                width: 400
                controller: stubController
                dragHost: proxy
                px: 1
                day: ({ date: new Date(2030, 2, 4), gridStart: 420, gridEnd: 1320, workStart: 480, workEnd: 1020,
                        step: 15, minGap: 30, minShown: 20, free: [],
                        items: [{ kind: "task", itemId: 9, summary: "Write the report", completed: false,
                                  collectionId: 1, start: 540, end: 600, lane: 0, lanes: 1, lo: 420, hi: 1320 }] })
                onBlockClicked: function(task) { parent.clicked.push(task.itemId) }
            }
        }
    }

    Component {
        id: flickScene
        Flickable {
            property alias card: agenda
            width: 300; height: 100
            contentWidth: 300; contentHeight: 600
            AgendaCard {
                id: agenda
                y: 500; width: 200
                controller: stubController
                task: scene.task
            }
        }
    }

    TestCase {
        name: "CardAccess"
        when: windowShown

        function init() {
            host.inspectorActive = false
            host.inspected = []
            host.edited = []
        }

        function frames(item) {
            let n = 0
            for (const child of item.children) {
                if (child instanceof Loader && child.item && child.item.border) {
                    n++
                }
            }
            return n
        }

        function tabFrom(item) {
            item.forceActiveFocus()
            keyClick(Qt.Key_Tab)
        }

        function findBlock(item) {
            if (item.isTask === true) {
                return item
            }
            for (const child of item.children) {
                const hit = findBlock(child)
                if (hit) {
                    return hit
                }
            }
            return null
        }

        function expectedName() {
            return ["Call the bank", i18n("Due") + " ", i18n("Overdue"), i18n("High priority (%1)", 1)]
        }

        function checkName(name) {
            for (const part of expectedName()) {
                verify(name.includes(part), "'" + part + "' in '" + name + "'")
            }
        }

        // X or Delete after a click act on the clicked card, not on the one focused before.
        function test_clickTakesTheFocus_data() {
            return [{ tag: "board", scene: kanbanScene }, { tag: "agenda", scene: agendaCardScene },
                    { tag: "agenda row", scene: agendaRowScene }, { tag: "timeline", scene: timelineScene }]
        }

        function test_clickTakesTheFocus(data) {
            const s = createTemporaryObject(data.scene, scene)
            const card = s.card || findBlock(s.timeline)
            waitForRendering(card)
            s.before.forceActiveFocus()
            mouseClick(card, card.width / 2, card.height - 3)
            verify(card.activeFocus)
            compare(frames(card), 0, "no frame after a click")
        }

        function test_kanbanCard() {
            const s = createTemporaryObject(kanbanScene, scene)
            compare(s.card.Accessible.role, Accessible.ListItem)
            checkName(s.card.Accessible.name)
            compare(frames(s.card), 0, "no frame without focus")

            tabFrom(s.before)
            verify(s.card.activeFocus, "Tab reaches the card")
            compare(frames(s.card), 1)

            keyClick(Qt.Key_Return)
            compare(s.opened, [7])
            keyClick(Qt.Key_Space)
            compare(s.opened, [7], "Space does nothing")

            host.inspectorActive = true
            keyClick(Qt.Key_Enter)
            compare(host.inspected, [7])
        }

        function test_agendaCard() {
            const s = createTemporaryObject(agendaCardScene, scene)
            compare(s.card.Accessible.role, Accessible.ListItem)
            checkName(s.card.Accessible.name)

            tabFrom(s.before)
            verify(s.card.activeFocus, "Tab reaches the card")
            compare(frames(s.card), 1)
            keyClick(Qt.Key_Return)
            compare(host.edited, [7])

            // Return on the check box inside is not the card's.
            keyClick(Qt.Key_Tab)
            verify(!s.card.activeFocus)
            keyClick(Qt.Key_Return)
            compare(host.edited, [7])
        }

        function test_agendaTaskRow() {
            const s = createTemporaryObject(agendaRowScene, scene)
            compare(s.card.Accessible.role, Accessible.ListItem)
            verify(s.card.Accessible.name.includes("09:00–10:00"), s.card.Accessible.name)

            tabFrom(s.before)
            verify(s.card.activeFocus, "Tab reaches the row")
            keyClick(Qt.Key_Return)
            compare(host.edited, [7])
        }

        function test_timelineBlock() {
            const s = createTemporaryObject(timelineScene, scene)
            const block = findBlock(s.timeline)
            verify(block, "the task block")
            compare(block.Accessible.role, Accessible.Button)
            verify(block.Accessible.name.includes("Write the report"), block.Accessible.name)
            verify(block.Accessible.name.includes("09:00–10:00"), block.Accessible.name)

            tabFrom(s.before)
            verify(block.activeFocus, "Tab reaches the block")
            keyClick(Qt.Key_Return)
            compare(s.clicked, [9])
            compare(host.edited, [9])
        }

        function test_focusScrollsIntoView() {
            const view = createTemporaryObject(flickScene, scene)
            view.card.forceActiveFocus(Qt.TabFocusReason)
            tryVerify(() => view.contentY + view.height >= view.card.y + view.card.height, 1000,
                      "scrolled to the card, contentY " + view.contentY)
        }
    }
}
