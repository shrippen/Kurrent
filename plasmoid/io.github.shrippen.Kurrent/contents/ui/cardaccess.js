// Keyboard and screen reader behaviour shared by the task rows, cards and blocks. Not a
// .pragma library: i18n() comes from the importing component.
.import "colors.js" as Colors

function priorityText(priority) {
    var band = Colors.priorityLabel(priority)
    if (band === "high") {
        return i18n("High priority (%1)", priority)
    }
    if (band === "medium") {
        return i18n("Medium priority (%1)", priority)
    }
    if (band === "low") {
        return i18n("Low priority (%1)", priority)
    }
    return i18n("Priority %1", priority)
}

// "Due Tomorrow"; `label` is the due date as the card writes it, "" without one.
function dueText(label) {
    return label ? i18n("Due") + " " + label : ""
}

// What a screen reader says, e.g. "Call the bank, Due Today, High priority (1)".
function name(task, when) {
    var parts = [task.summary || i18n("(Untitled)")]
    if (task.completed === true) {
        parts.push(i18n("Completed"))
    }
    if (when) {
        parts.push(when)
    }
    if (task.overdueDays > 0) {
        parts.push(i18n("Overdue"))
    }
    if (task.priority > 0) {
        parts.push(priorityText(task.priority))
    }
    return parts.join(", ")
}

// Return / Enter on a card does what a click does (card.activate). Keys bubbling up from a
// check box or button inside it are not the card's.
function enter(card, event) {
    if (!card.activeFocus || card.interactionsSuspended || event.isAutoRepeat) {
        event.accepted = false
        return
    }
    card.activate(1, event.modifiers)
}

// The row, card or block with a task that holds `item` (itself or around it), or null.
function cardOf(item) {
    for (var card = item; card; card = card.parent) {
        if (card.task && card.task.itemId >= 0 && typeof card.activate === "function") {
            return card
        }
    }
    return null
}

// The scroll position that shows [start, start + size]; unchanged when it already does.
function scrolled(pos, start, size, viewSize, origin, contentSize) {
    if (start >= pos && start + size <= pos + viewSize) {
        return pos
    }
    var next = start < pos ? start : Math.min(start, start + size - viewSize)
    return Math.max(origin, Math.min(next, origin + contentSize - viewSize))
}

// Tab also reaches cards outside the viewport: scroll every Flickable around `item` to it.
function reveal(item) {
    for (var view = item.parent; view; view = view.parent) {
        if (view.contentItem === undefined || view.contentY === undefined) {
            continue
        }
        var at = view.contentItem.mapFromItem(item, 0, 0)
        view.contentX = scrolled(view.contentX, at.x, item.width, view.width, view.originX, view.contentWidth)
        view.contentY = scrolled(view.contentY, at.y, item.height, view.height, view.originY, view.contentHeight)
    }
}
