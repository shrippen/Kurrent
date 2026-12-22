import QtQuick
import "../cardaccess.js" as CardAccess

// E, X, T and Delete. They act on the task the keyboard is on (the card with the focus frame),
// else on the list row clicked last. In the other views that row is not on screen, so without a
// focused card they do nothing there.
Item {
    id: root

    property var controller: null
    /** Opens the full editor (FullView). */
    property var host: null
    property Item taskList: null
    /** True while the full editor covers the tasks. */
    property bool suspended: false

    readonly property Item card: CardAccess.cardOf(Window.activeFocusItem)
    readonly property var targetId: {
        if (suspended) {
            return -1
        }
        if (card) {
            return card.task.itemId
        }
        return taskList && taskList.visible ? taskList.selectedItemId : -1
    }

    Shortcut {
        sequence: "E"
        enabled: root.targetId >= 0
        onActivated: {
            if (!root.card) {
                root.taskList.openSelectedFullEditor()
                return
            }
            root.host.openFullEditor(root.card.taskSnapshot ? root.card.taskSnapshot() : root.card.task)
        }
    }
    Shortcut {
        sequence: "X"
        enabled: root.targetId >= 0
        onActivated: root.controller.setTaskCompleted(root.targetId, true)
    }
    Shortcut {
        sequence: "T"
        enabled: root.targetId >= 0
        onActivated: root.controller.rescheduleTask(root.targetId, "tomorrow")
    }
    Shortcut {
        sequence: StandardKey.Delete
        enabled: root.targetId >= 0
        onActivated: root.taskList.requestDelete(root.targetId)
    }
}
