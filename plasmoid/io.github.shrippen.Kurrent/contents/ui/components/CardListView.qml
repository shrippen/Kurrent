import QtQuick
import QtQuick.Controls as QQC2
import "../cardaccess.js" as CardAccess
import "../focus.js" as Focus

// A list of task rows or cards. It keeps no current row: a ListView gives the focus to that one as
// soon as the focused row moves or goes, and E, X, T and Delete then took a task nobody chose.
// The arrow keys would make a row current again; Tab reaches the rows.
ListView {
    id: root

    /** The focus came to this task's row or a button in it; -1: to a row nobody chose. */
    signal rowFocused(var itemId)

    readonly property Item focusItem: Window.activeFocusItem
    property Item lastCard: null
    property var lastId: -1

    onFocusItemChanged: {
        const card = CardAccess.cardOf(focusItem)
        if (!card || !Focus.inside(card, root)) {
            // The way back from a popup may lead over the window itself.
            const popup = !focusItem || focusItem === Window.contentItem
                    || Focus.inside(focusItem, QQC2.Overlay.overlay)
            lastCard = popup ? lastCard : null
            // A row waiting for its next task; the next popup would come back to it.
            if (!card && focusItem !== root && Focus.inside(focusItem, root)) {
                Qt.callLater(refuse, focusItem)
            }
            return
        }
        // Rows are used again. A closing popup gives the focus back to its row, which may show
        // another task by now: refuse it, until the user comes to the row.
        if (card === lastCard && card.task.itemId !== lastId) {
            rowFocused(-1)
            Qt.callLater(refuse, card) // Qt and the palette both give it back
            return
        }
        lastCard = card
        lastId = card.task.itemId
        rowFocused(lastId)
    }

    function refuse(row) {
        lastCard = null
        if (Focus.inside(focusItem, row)) {
            focusItem.focus = false
        }
    }

    currentIndex: -1
    keyNavigationEnabled: false
    // With a new model Qt makes the first row current, and focused if the list was.
    onModelChanged: {
        if (currentItem) {
            currentItem.focus = false
        }
        currentIndex = -1
    }
}
