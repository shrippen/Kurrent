import QtQuick
import QtTest
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/components"
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/views"

// Every editor hands back the task as it was when it opened, so that a change from elsewhere in the
// meantime is kept (TaskController::updateTaskFull).
Item {
    id: scene
    width: 700; height: 800

    readonly property var shownTask: ({ itemId: 1, uid: "t1", summary: "Review", collectionId: 10 })

    QtObject {
        id: fakeController
        property int revision: 1
        property var saved: null
        property var viewTaskCounts: ({})
        property var collectionModel: null
        function editBase(itemId) { return itemId + "@" + revision }
        function updateTaskFull(itemId, fields, opened) { saved = { itemId: itemId, fields: fields, opened: opened } }
        function projectChoices(collectionId, scope) { return [] }
        function taskSnapshotById(id) { return scene.shownTask }
        function childTasks(uid) { return [] }
    }

    Component { id: sheet; TaskEditorSheet { anchors.fill: parent; controller: fakeController; task: scene.shownTask } }
    Component { id: inline; TaskInlineEditor { width: 500; controller: fakeController; task: scene.shownTask } }
    Component { id: inspector; TaskInspector { width: 500; height: 700; controller: fakeController; itemId: 1 } }

    TestCase {
        name: "EditorBase"
        when: windowShown

        function init() {
            fakeController.revision = 1
            fakeController.saved = null
        }

        function test_sheet() {
            const editor = createTemporaryObject(sheet, scene)
            editor.open()
            fakeController.revision = 2
            editor.accept()
            compare(fakeController.saved.opened, "1@1")
            verify(!("collectionId" in fakeController.saved.fields), "the project was not changed here")
        }

        function test_inline() {
            const editor = createTemporaryObject(inline, scene)
            editor.loadFromTask()
            fakeController.revision = 2
            editor.save()
            compare(fakeController.saved.opened, "1@1")
        }

        function test_inspector() {
            const editor = createTemporaryObject(inspector, scene)
            editor.startEditing()
            fakeController.revision = 2
            editor.saveEditing()
            compare(fakeController.saved.opened, "1@1")
        }
    }
}
