import QtQuick
import ".."
import "../cardaccess.js" as CardAccess
import "../focus.js" as Focus

// E, X, T and Delete. They act on the task that has the focus (by Tab or by a click), else on the list row clicked last. In the other views that row is not on screen, so without a
// focused card they do nothing there.
Item {
    id: root

    property var controller: null
    /** Opens the full editor (FullView); only a focus inside it counts. */
    property Item host: null
    property Item taskList: null
    /** True while the full editor covers the tasks. */
    property bool suspended: false
    /** The Agenda has its own T: day view. */
    readonly property bool agendaShown: !!controller && controller.mainPaneMode === Design.viewModeCalendar
            && !(taskList && taskList.visible)

    /** The user completes or deletes this task: its row is about to go. */
    signal leaving(var itemId)

    // On the desktop other widgets and the folder view share the window: their keys are not ours.
    readonly property bool focusElsewhere: {
        const focused = Window.activeFocusItem
        return !!focused && focused !== Window.contentItem && !Focus.inside(focused, host)
    }
    // A card keeps the focus while its view is hidden: it is no target then.
    readonly property Item card: {
        const focused = CardAccess.cardOf(Window.activeFocusItem)
        return focused && focused.visible ? focused : null
    }
    // T moves the row and X or Delete may remove it: the focus falls to the list, and the keys
    // stay with that task until the user goes elsewhere; the palette, which gives the focus back
    // (by way of the window), is not elsewhere.
    property var lastFocused: -1
    readonly property var focusItem: Window.activeFocusItem
    onFocusItemChanged: {
        if (suspended || !focusItem || focusItem === Window.contentItem) {
            return
        }
        const focused = CardAccess.cardOf(focusItem)
        if (focused) {
            lastFocused = focused.task.itemId
        } else if (!(focusItem instanceof ListView)) {
            lastFocused = -1
        }
    }
    readonly property var targetId: {
        if (suspended || focusElsewhere) {
            return -1
        }
        if (card) {
            return card.task.itemId
        }
        if (!taskList || !taskList.visible) {
            return -1
        }
        return lastFocused >= 0 ? lastFocused : taskList.selectedItemId
    }

    // No repeats: a held key would go on to the row that moves up.
    Shortcut {
        autoRepeat: false
        sequence: "E"
        enabled: root.targetId >= 0
        onActivated: {
            if (!root.card) {
                root.taskList.openRow(root.targetId)
                return
            }
            root.host.openFullEditor(root.card.taskSnapshot ? root.card.taskSnapshot() : root.card.task)
        }
    }
    Shortcut {
        autoRepeat: false
        sequence: "X"
        enabled: root.targetId >= 0
        onActivated: {
            const itemId = root.targetId
            root.leaving(itemId)
            root.controller.setTaskCompleted(itemId, true)
        }
    }
    Shortcut {
        autoRepeat: false
        sequence: "T"
        enabled: root.targetId >= 0 && !root.agendaShown
        onActivated: root.controller.rescheduleTask(root.targetId, "tomorrow")
    }
    Shortcut {
        autoRepeat: false
        sequence: StandardKey.Delete
        enabled: root.targetId >= 0
        onActivated: {
            const itemId = root.targetId
            root.leaving(itemId)
            root.taskList.requestDelete(itemId)
        }
    }
}
