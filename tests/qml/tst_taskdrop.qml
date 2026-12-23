import QtQuick
import QtTest
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/components"
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/dropnow.js" as DropNow

// A drop counts for the task under the pointer at the moment of the release.
Item {
    id: scene
    width: 500; height: 200

    property var drops: []

    QtObject {
        id: fakeController
        function setTaskCompleted(itemId, completed) {}
    }
    QtObject {
        id: fakeList
        property var selectedItemId: -1
        property bool multiSelectEnabled: false
        function acceptDropAsParent(uid) { scene.drops.push(uid); return true }
    }

    Flickable {
        id: view
        anchors.fill: parent
        contentHeight: 600
        Column {
            Repeater {
                id: rows
                model: [{ itemId: 1, uid: "t1", summary: "One" }, { itemId: 2, uid: "t2", summary: "Two" }]
                TaskDelegate {
                    required property var modelData
                    width: 500; height: 60
                    controller: fakeController
                    taskListRoot: fakeList
                    model: modelData
                    index: 0
                }
            }
        }
    }

    Rectangle {
        id: proxy
        width: 40; height: 20
        Drag.keys: ["application/x-kurrent-task"]
        Drag.dragType: Drag.Internal
    }

    TestCase {
        name: "TaskDrop"
        when: windowShown

        function init() {
            scene.drops = []
            view.contentY = 0
            proxy.x = 200
            proxy.y = 20
            proxy.Drag.active = true
            proxy.y = 21
            wait(20)
        }

        function cleanup() {
            proxy.Drag.active = false
        }

        // The list scrolled by one row since the pointer last moved.
        function test_scrolledSinceTheLastMove() {
            view.contentY = 60
            wait(20)
            DropNow.drop(proxy)
            compare(scene.drops, ["t2"])
        }

        // The task went while another was held over it. No target is not "no parent".
        function test_targetGone() {
            rows.itemAt(0).model = {}
            wait(20)
            DropNow.drop(proxy)
            compare(scene.drops, [])
        }
    }
}
