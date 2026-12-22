import QtQuick
import QtTest
import org.kde.kirigami as Kirigami
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/components"
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/views"

// The inspector shows meeting link, attendees and map of a task, like the full editor,
// and nothing of it for a task without them.
Item {
    id: scene
    width: 600; height: 700

    // As wide as the content of the inspector (FullView: 17 grid units, less its margins).
    readonly property int narrowWidth: Kirigami.Units.gridUnit * 15
    readonly property string meetUrl: "https://meet.example.org/a-very-long-room-name/that-cannot-fit-into-the-inspector?pin=1234567890"
    readonly property string names: "<b>Ada</b>, grace.hopper.with.a.very.long.address.indeed@example.org"

    QtObject {
        id: fakeController
        property var viewTaskCounts: ({})
        property var collectionModel: null
        property var tasks: ({
            1: { itemId: 1, uid: "t1", summary: "Review", joinUrl: scene.meetUrl,
                 attendees: scene.names.split(", "),
                 geoUrl: "https://www.openstreetmap.org/?mlat=52.5&mlon=13.4" },
            2: { itemId: 2, uid: "t2", summary: "Plain", joinUrl: "", attendees: [], geoUrl: "" }
        })
        property var joined: []
        property var mapped: []

        function taskSnapshotById(id) { return tasks[id] || ({}) }
        function childTasks(uid) { return [] }
        function openJoinLink(id) { joined.push(id) }
        function openMapLink(id) { mapped.push(id) }
    }

    TaskInspector {
        id: inspector
        width: Kirigami.Units.gridUnit * 17
        height: parent.height
        controller: fakeController
    }

    Component {
        id: narrowRows
        InspectorLinks {
            width: scene.narrowWidth
            controller: fakeController
            task: fakeController.tasks[1]
            labelWidth: Kirigami.Units.gridUnit * 5
            labelFont: Kirigami.Theme.smallFont
        }
    }

    TestCase {
        name: "TaskInspector"
        when: windowShown

        // The visible label or button below `item` that reads `text`.
        function shown(item, text) {
            if (!item.visible) {
                return null
            }
            if (item.text === text) {
                return item
            }
            for (const child of item.children) {
                const hit = shown(child, text)
                if (hit) {
                    return hit
                }
            }
            return null
        }

        function init() {
            fakeController.joined = []
            fakeController.mapped = []
        }

        function test_showsLinkAttendeesAndMap() {
            inspector.itemId = 1
            tryVerify(() => shown(inspector, scene.meetUrl), 2000, "the link")
            const people = shown(inspector, scene.names)
            verify(people, "the attendees")
            // Server text is never read as rich text.
            compare(people.textFormat, Text.PlainText)
            compare(shown(inspector, scene.meetUrl).textFormat, Text.PlainText)

            waitForRendering(inspector)
            mouseClick(shown(inspector, i18n("Open / Join")))
            compare(fakeController.joined, [1])
            mouseClick(shown(inspector, i18n("Open map")))
            compare(fakeController.mapped, [1])
        }

        function test_longTextStaysInside() {
            const rows = createTemporaryObject(narrowRows, scene, { z: 1 })
            waitForRendering(rows)
            const link = shown(rows, scene.meetUrl)
            tryVerify(() => link.truncated, 2000, "the long link elides")
            for (const text of [scene.meetUrl, scene.names, i18n("Open / Join"), i18n("Open map")]) {
                const item = shown(rows, text)
                verify(item.mapToItem(rows, item.width, 0).x <= rows.width, "inside the rows: " + text)
            }
        }

        function test_nothingWithoutValues() {
            inspector.itemId = 2
            tryVerify(() => shown(inspector, "Plain"), 2000, "the task")
            for (const text of [i18n("Link"), i18n("Assignees"), i18n("Open / Join"), i18n("Open map")]) {
                verify(!shown(inspector, text), "no " + text)
            }
        }
    }
}
