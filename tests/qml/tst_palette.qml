import QtQuick
import QtTest
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/components"

// The command palette (Ctrl+K): one field that adds a task and finds open ones.
Item {
    id: scene
    width: 700; height: 500

    property int plainX: 0
    Shortcut { sequence: "X"; onActivated: scene.plainX++ }

    Item {
        id: host
        anchors.fill: parent
        property bool inspectorActive: false
        property var calls: []
        function inspectTask(itemId) { calls.push("inspect " + itemId) }
        function openFullEditor(task) { calls.push("edit " + task.itemId) }
    }
    TextInput { id: before }
    QuickAddField { id: otherField; y: 400; width: 300; controller: fake }
    Shortcut { sequence: "Ctrl+K"; onActivated: scene.asked++ }
    property int asked: 0

    QtObject {
        id: fake
        property var calls: []
        property var tasks: []
        property bool exists: false
        property var asked: []
        property var due: null
        signal sidebarCountsChanged()

        // Stand-in for Quick Add: a trailing "tomorrow" is a token.
        function parseQuickAdd(text, language, projects) {
            return { summary: text.replace(/ ?tomorrow$/, "").trim(), hasDate: false, priority: 0, labels: [],
                     hasDue: !!due, due: due }
        }
        function suggestQuickAdd() { return { items: [] } }
        function writableProjects() { return [] }
        function newTaskTarget() { return { ask: false, collectionId: 10 } }
        function createTask(text, collectionId) { calls.push("create " + text) }
        function paletteMatches(title) {
            asked.push(title)
            return { tasks: tasks, exists: exists }
        }
        function taskSnapshotById(itemId) { return tasks.find(t => t.itemId === itemId) || ({}) }
        function setTaskCompleted(itemId, completed) {
            calls.push("completed " + itemId + " " + completed)
            tasks = tasks.map(t => t.itemId === itemId ? Object.assign({}, t, { completed: completed }) : t)
            sidebarCountsChanged()
        }
        function rescheduleTask(itemId, preset) { calls.push(preset + " " + itemId) }
    }

    TaskPalette {
        id: palette
        host: host
        controller: fake
    }

    SignalSpy {
        id: created
        target: palette
        signalName: "created"
    }

    TestCase {
        name: "Palette"
        when: windowShown

        function init() {
            failOnWarning(/TypeError|ReferenceError/)
            host.calls = []
            host.inspectorActive = false
            fake.calls = []
            fake.asked = []
            fake.exists = false
            fake.tasks = [{ itemId: 1, summary: "Call the bank", completed: false },
                          { itemId: 2, summary: "Call mum", completed: false }]
            scene.plainX = 0
            before.forceActiveFocus()
            palette.open()
            tryVerify(() => palette.opened)
        }

        function cleanup() {
            palette.close()
            tryVerify(() => !palette.visible)
        }

        function type(text) {
            for (const c of text) {
                keyClick(c)
            }
        }

        function test_typingAsksForTheTitle() {
            compare(palette.rows.length, 0, "nothing without text")
            type("call tomorrow")
            compare(palette.title, "call")
            compare(fake.asked[fake.asked.length - 1], "call")
            compare(palette.rows.length, 3, "the add row and two tasks")
            compare(palette.current, 0)
        }

        function test_tokensAloneFindNothing() {
            type("tomorrow")
            // Prefixes of the token are still words; the token itself asks for nothing.
            compare(palette.found.length, 0)
            compare(palette.title, "tomorrow", "added as typed")
            compare(fake.asked.indexOf(""), -1)
        }

        function test_lettersInTheFieldAreText() {
            type("jkxte/")
            compare(palette.title, "jkxte/")
            compare(fake.calls, [])
            compare(host.calls, [])
            compare(scene.plainX, 0, "the list's shortcuts stay quiet")
        }

        function test_enterAdds() {
            type("call")
            keyClick(Qt.Key_Return)
            compare(fake.calls, ["create call"])
            tryVerify(() => !palette.visible)
            verify(before.activeFocus, "the focus is back")
        }

        function test_moveCompleteReopen() {
            type("call")
            keyClick(Qt.Key_Down)
            compare(palette.current, 1)
            keyClick(Qt.Key_J)
            compare(palette.current, 2)
            keyClick(Qt.Key_K)
            compare(palette.current, 1)

            keyClick(Qt.Key_X)
            compare(fake.calls, ["completed 1 true"])
            compare(palette.rows.length, 3, "the completed task stays")
            keyClick(Qt.Key_X)
            compare(fake.calls[1], "completed 1 false")
            keyClick(Qt.Key_T)
            compare(fake.calls[2], "tomorrow 1")
            compare(scene.plainX, 0)
        }

        function test_upAndSlashReturnToTheField() {
            type("call")
            keyClick(Qt.Key_Tab)
            keyClick(Qt.Key_Slash)
            type("x")
            compare(palette.title, "callx")

            keyClick(Qt.Key_Down)
            keyClick(Qt.Key_Up)
            compare(palette.current, 0)
            keyClick(Qt.Key_Up)
            type("y")
            compare(palette.title, "callxy")
        }

        function test_eOpensTheEditor() {
            type("call")
            keyClick(Qt.Key_Down)
            keyClick(Qt.Key_E)
            compare(host.calls, ["edit 1"])
            tryVerify(() => !palette.visible)
        }

        function test_enterOpensInTheInspector() {
            host.inspectorActive = true
            type("call")
            keyClick(Qt.Key_Down)
            keyClick(Qt.Key_J)
            keyClick(Qt.Key_Return)
            compare(host.calls, ["inspect 2"])
        }

        function test_existingTitleIsNotCreatedByEnter() {
            fake.exists = true
            type("call the bank")
            compare(palette.current, 1, "the task that exists is preselected")
            verify(palette.exists)
            keyClick(Qt.Key_Return)
            compare(fake.calls, [])
            compare(host.calls, ["edit 1"])
        }

        function test_existingTitleCanStillBeAdded() {
            fake.exists = true
            type("call the bank")
            keyClick(Qt.Key_Down)
            keyClick(Qt.Key_Up)
            keyClick(Qt.Key_Return)
            compare(fake.calls, ["create call the bank"])
        }

        function test_escapeCloses() {
            type("call")
            keyClick(Qt.Key_Down)
            keyClick(Qt.Key_Escape)
            tryVerify(() => !palette.visible)
            verify(before.activeFocus)
        }

        // Not "delete to the end of the line", which a text field may do with it.
        function test_shortcutFromATextField() {
            palette.close()
            tryVerify(() => !palette.visible)
            otherField.text = "Call mum"
            otherField.forceActiveFocus()
            scene.asked = 0
            keyClick(Qt.Key_K, Qt.ControlModifier)
            compare(scene.asked, 1)
            compare(otherField.text, "Call mum")
        }

        // Deleted elsewhere: x must not hit the row that moved up.
        function test_selectionStaysOnItsTask() {
            fake.tasks = fake.tasks.concat([{ itemId: 3, summary: "Call dad", completed: false }])
            type("call")
            keyClick(Qt.Key_Down)
            keyClick(Qt.Key_J)
            fake.tasks = fake.tasks.filter(t => t.itemId !== 1)
            fake.sidebarCountsChanged()
            keyClick(Qt.Key_X)
            compare(fake.calls, ["completed 2 true"])

            // The chosen task itself is gone: nothing is chosen for you.
            fake.tasks = fake.tasks.filter(t => t.itemId !== 2)
            fake.sidebarCountsChanged()
            compare(palette.current, palette.addRow)
        }

        // A series stays open when done, so every repeat of a held x moved it on by one more.
        function test_heldKeyActsOnce() {
            type("call")
            keyClick(Qt.Key_Down)
            for (const key of [Qt.Key_X, Qt.Key_T, Qt.Key_E]) {
                verify(palette.taskKey({ key: key, isAutoRepeat: true }), "the key is still ours")
            }
            compare(fake.calls, [])
            palette.taskKey({ key: Qt.Key_X, isAutoRepeat: false })
            compare(fake.calls, ["completed 1 true"])
        }

        // "Call 18:00" is due today or tomorrow; the add row says which.
        function test_timeAloneIsNamed() {
            fake.due = new Date(2026, 11, 23, 18, 0)
            type("call")
            fake.due = null
            verify(palette.recognised().includes("18:00") || palette.recognised().includes("6:00"), palette.recognised())
        }

        // The Focus layout shows the project and section the new task went to.
        function test_tellsWhatItCreated() {
            created.clear()
            type("eggs")
            keyClick(Qt.Key_Return)
            compare(created.count, 1)
            compare(created.signalArguments[0][0], "eggs")
            compare(created.signalArguments[0][1], 10)
        }

        function test_reopensEmpty() {
            type("call")
            keyClick(Qt.Key_Escape)
            tryVerify(() => !palette.visible)
            palette.open()
            tryVerify(() => palette.opened)
            compare(palette.typed, "")
            compare(palette.rows.length, 0)
        }
    }
}
