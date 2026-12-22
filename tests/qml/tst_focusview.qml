import QtQuick
import QtTest
import org.kde.plasma.plasmoid
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/views"

// The Focus layout against a controller that filters like the real one: sections with their
// counts, the add-or-search line, the project chips and the rows' check boxes.
Item {
    id: scene
    width: 700; height: 700

    QtObject {
        id: lists
        property int count: 2
    }

    QtObject {
        id: fake
        property int kanbanRevision: 1
        property string emptyKind: ""
        property var collectionModel: lists
        property bool canUndo: false
        property string searchQuery: ""
        property string undoLabel: ""
        property int conflictItemId: -1
        property var all: []
        property var created: []
        property var completed: []
        property var stored: []
        signal error(string message)

        function focusRows(search, collectionId) {
            return all.filter(task => (collectionId <= 0 || task.collectionId === collectionId)
                                      && task.summary.includes(search))
        }
        function projectChoices(currentId, scope) {
            return [{ collectionId: 10, name: "Home" }, { collectionId: 20, name: "Work" }]
        }
        function writableProjects() { return projectChoices(-1, "all") }
        function parseQuickAdd(text) { return { summary: text.replace(/ !high$/, ""), hasDue: text.includes("today") } }
        function suggestQuickAdd() { return {} }
        function createTask(text, collectionId) { created.push([text, collectionId]) }
        property var selectedCollectionId: 20
        property var asked: []
        function newTaskTarget(selected) {
            asked.push(selected)
            return { collectionId: 10, ask: false }
        }
        function setTaskCompleted(itemId, done) {
            completed.push(itemId)
            all = all.filter(task => task.itemId !== itemId)
            kanbanRevision++
        }
        function storeSetting(key, value) { stored.push([key, value]) }
        function taskAppName() { return "" }
    }

    Item {
        id: host
        property var opened: []
        function openFullEditor(task) { opened.push(task.itemId) }
    }

    function task(itemId, summary, horizon, collectionId, overdueDays) {
        return { itemId: itemId, summary: summary, horizon: horizon, collectionId: collectionId,
                 collectionName: collectionId === 10 ? "Home" : "Work", overdueDays: overdueDays || 0 }
    }

    Component {
        id: views
        FocusView {
            anchors.fill: parent
            controller: fake
            dragHost: host
        }
    }

    TestCase {
        name: "FocusView"
        when: windowShown

        function init() {
            fake.all = [scene.task(1, "rent", "now", 20, 3), scene.task(2, "milk", "now", 10),
                        scene.task(3, "taxes", "soon", 20), scene.task(4, "attic", "someday", 10)]
            fake.created = []
            fake.asked = []
            fake.completed = []
            fake.stored = []
            host.opened = []
        }

        function view() {
            const item = createTemporaryObject(views, scene)
            verify(item, "the view")
            waitForRendering(item)
            return item
        }

        function part(item, name) {
            let found = null
            tryVerify(() => (found = findChild(item, name)) !== null, 1000, name)
            return found
        }

        function keys(item) {
            return item.rows.map(row => row.key)
        }

        function test_sections() {
            const item = view()
            compare(keys(item), ["head:now", "task:1", "task:2", "head:soon", "task:3", "head:someday"],
                    "Someday starts collapsed")
            compare(part(item, "head:now").text, i18n("Now") + "  2")
            compare(part(item, "head:someday").text, i18n("Someday") + "  1")
            compare(part(part(item, "task:1"), "overdue").text, i18np("%1 day overdue", "%1 days overdue", 3))
            compare(part(part(item, "task:1"), "title").textFormat, Text.PlainText)
            mouseClick(part(item, "head:someday"))
            tryVerify(() => keys(item).includes("task:4"))
        }

        function test_emptyNow() {
            fake.all = [scene.task(3, "taxes", "soon", 20)]
            const item = view()
            compare(part(item, "emptyNow").text, i18n("Nothing due today"))
        }

        // Without a date it lands in Someday, which would hide it.
        function test_newTaskIsShown() {
            const item = view()
            item.addLine.forceActiveFocus()
            item.addLine.text = "call today"
            keyClick(Qt.Key_Return)
            compare(item.openSections.someday, false)
            item.addLine.text = "call"
            keyClick(Qt.Key_Return)
            compare(fake.created.length, 2)
            compare(item.openSections.someday, true)
        }

        // KRunner's "search": the classic list has its own field, here the line takes it.
        function test_searchFromOutside() {
            const item = view()
            fake.searchQuery = "milk"
            item.focusSearch()
            compare(item.addLine.text, "milk")
            compare(fake.searchQuery, "")
            verify(keys(item).includes("task:2") && !keys(item).includes("task:1"))
        }

        function test_typingFiltersAndEnterAdds() {
            const item = view()
            item.focusSearch()
            for (const c of "attic") {
                keyClick(c)
            }
            // A hit shows in a collapsed section too.
            tryCompare(item, "search", "attic")
            compare(keys(item), ["head:now", "empty", "head:soon", "head:someday", "task:4"])
            keyClick(Qt.Key_Escape)
            tryCompare(item, "search", "")

            for (const c of "eggs") {
                keyClick(c)
            }
            keyClick(Qt.Key_Return)
            compare(fake.created, [["eggs", 10]])
            compare(fake.asked, [-1], "not the sidebar's project, which is out of sight")
            compare(item.addLine.text, "")
        }

        function test_chipFilters() {
            const item = view()
            mouseClick(part(item, "chip20"))
            compare(keys(item), ["head:now", "task:1", "head:soon", "task:3", "head:someday"])
            // A new task goes to the chosen project.
            item.focusNewTask()
            keyClick("x")
            keyClick(Qt.Key_Return)
            compare(fake.created, [["x", 20]])
            mouseClick(part(item, "chipAll"))
            compare(keys(item).length, 7, "Someday is open for the new task")
        }

        // "@project", or a chip whose list is read-only: the chip would hide the new task.
        function test_chipLetsTheNewTaskShow() {
            const item = view()
            mouseClick(part(item, "chip20"))
            item.addLine.created("x", 10)
            compare(item.collectionId, -1)
            mouseClick(part(item, "chip20"))
            item.addLine.created("x", 20)
            compare(item.collectionId, 20)
        }

        function test_clickOpens() {
            const item = view()
            mouseClick(part(part(item, "task:2"), "title"))
            compare(host.opened, [2])
        }

        // Tab goes to the box in the row as well: the keyboard stays in the list.
        function test_checkByKeyboard() {
            const item = view()
            part(part(item, "task:1"), "check").forceActiveFocus(Qt.TabFocusReason)
            compare(item.selectedItemId, 1)
            keyClick(Qt.Key_Space)
            compare(fake.completed, [1])
            tryCompare(item, "selectedItemId", 2)
        }

        // Gone by itself (another device): the next key must not hit the neighbour.
        function test_foreignRemovalFreesTheKeys() {
            const item = view()
            part(item, "task:1").forceActiveFocus(Qt.TabFocusReason)
            fake.setTaskCompleted(1, true)
            tryVerify(() => part(item, "head:now").activeFocus)
            compare(item.selectedItemId, -1)
        }

        // Delete was called off, or the keyboard went elsewhere: the task is not leaving.
        function test_leavingIsForgotten() {
            Plasmoid.configuration = { confirmDelete: true }
            const item = view()
            part(item, "task:1").forceActiveFocus(Qt.TabFocusReason)
            item.leaving = 1
            item.requestDelete(1)
            const dialog = part(item, "confirmDelete")
            tryVerify(() => dialog.opened)
            dialog.reject()
            compare(item.leaving, -1)
            Plasmoid.configuration = {}

            item.leaving = 1
            part(item, "task:2").forceActiveFocus(Qt.TabFocusReason)
            compare(item.leaving, -1)
        }

        function test_checkCompletes() {
            const item = view()
            mouseClick(part(part(item, "task:2"), "check"))
            compare(fake.completed, [2])
            tryVerify(() => !keys(item).includes("task:2"))
        }

        function test_completeNeedsModifier() {
            Plasmoid.configuration = { completeNeedsModifier: true }
            const item = view()
            const check = part(part(item, "task:2"), "check")
            mouseClick(check)
            compare(fake.completed, [])
            verify(!check.checked)
            mouseClick(check, check.width / 2, check.height / 2, Qt.LeftButton, Qt.ShiftModifier)
            compare(fake.completed, [2])
            Plasmoid.configuration = {}
        }

        function test_keyboard() {
            const item = view()
            const row = part(item, "task:1")
            row.forceActiveFocus(Qt.TabFocusReason)
            compare(item.selectedItemId, 1, "the shortcuts act on the focused row")
            compare(row.Accessible.role, Accessible.ListItem)
            verify(row.Accessible.name.includes(i18n("Overdue")), row.Accessible.name)
            keyClick(Qt.Key_Return)
            compare(host.opened, [1])
            item.openRow(item.selectedItemId)
            compare(host.opened, [1, 1])

            // The keyboard stays in the list when the focused task goes.
            item.leaving = 1
            fake.setTaskCompleted(1, true)
            tryCompare(item, "selectedItemId", 2)
        }

        function test_headerByKeyboard() {
            const item = view()
            const head = part(item, "head:someday")
            head.forceActiveFocus(Qt.TabFocusReason)
            keyClick(Qt.Key_Space)
            tryVerify(() => keys(item).includes("task:4"))
            // The new header takes the focus over.
            tryVerify(() => part(item, "head:someday").activeFocus)
            compare(item.selectedItemId, -1)
        }

        function test_backToClassic() {
            const item = view()
            mouseClick(part(item, "classicButton"))
            compare(fake.stored, [["layout", "classic"]])
        }
    }
}
