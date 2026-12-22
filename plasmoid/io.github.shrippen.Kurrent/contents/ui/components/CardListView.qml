import QtQuick
import "../cardaccess.js" as CardAccess
import "../focus.js" as Focus

// A list of task rows or cards. It keeps no current row: a ListView gives the focus to that one as
// soon as the focused row moves or goes, and E, X, T and Delete then took a task nobody chose.
// The arrow keys would make a row current again; Tab reaches the rows.
ListView {
    id: root

    /** The focus came to this task's row or a button in it. */
    signal rowFocused(var itemId)

    readonly property Item focusedCard: CardAccess.cardOf(Window.activeFocusItem)
    onFocusedCardChanged: {
        if (focusedCard && Focus.inside(focusedCard, root)) {
            rowFocused(focusedCard.task.itemId)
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
