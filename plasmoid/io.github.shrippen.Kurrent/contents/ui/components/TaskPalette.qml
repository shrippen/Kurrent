import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import QtQuick.Window
import org.kde.kirigami 2.20 as Kirigami
import "../cardaccess.js" as CardAccess
import "../datetime.js" as DateTime
import ".."
import "../Kante"

// The command palette (Ctrl+K): one field that adds a task and finds open ones.
//
//   [ Call the bank tomorrow        ]   field: Quick Add, searches while typing
//     Add: Call the bank · Due Tue …    row 0: Enter saves what the field says
//     Call the bank        Due today    rows 1…: open tasks, x t e Enter act on them
//
// Down/Tab go into the rows (j/k move), "/" or Up on the first row go back to the field.
QQC2.Popup {
    id: root

    /** The full view: inspectorActive, inspectTask(itemId), openFullEditor(task). */
    required property Item host
    property var controller: null
    /** See TaskQuickAdd. */
    signal created(string text, var collectionId)
    /** Target of a new task, see TaskQuickAdd. */
    property var collectionId: -1
    property bool followsSidebar: true
    property string hiddenProjects: ""

    readonly property int addRow: 0
    readonly property string typed: quick.text.trim()
    readonly property var parsed: quick.parsed || ({})
    readonly property string title: parsed.summary || typed
    /** The tasks found for the typed title. */
    property var found: []
    /** The task that already has the typed title, -1 without one. */
    property var sameId: -1
    readonly property bool exists: found.some(task => task.itemId === sameId && !task.completed)
    readonly property var rows: typed.length ? [null].concat(found) : []
    property int current: addRow
    property string lastQuery: ""
    property Item returnTo: null

    parent: host
    popupType: QQC2.Popup.Item
    modal: true
    dim: true
    focus: true
    padding: Design.spaceSmall
    width: Math.min(Kirigami.Units.gridUnit * 32, host.width - Design.spaceMedium * 2)
    height: Math.min(implicitHeight, host.height - y - Design.spaceMedium)
    x: Math.round((host.width - width) / 2)
    y: Design.spaceLarge
    closePolicy: QQC2.Popup.CloseOnEscape | QQC2.Popup.CloseOnPressOutside

    QQC2.Overlay.modal: Rectangle {
        color: Qt.rgba(0, 0, 0, Design.overlayDim)
    }

    // A property, not a child: children go into the content.
    readonly property Item skin: KantePopupSkin { popup: root }

    function search() {
        // A title of tokens only ("tomorrow") finds nothing.
        const query = typed.length ? (parsed.summary || "") : ""
        if (query === lastQuery) {
            return
        }
        lastQuery = query
        const result = query.length ? controller.paletteMatches(query) : ({})
        const tasks = result.tasks || []
        sameId = result.exists ? tasks[0].itemId : -1
        found = tasks
        // Preselect the task that exists, so Enter does not create it a second time.
        current = result.exists ? 1 : addRow
    }

    // The shown tasks as they are now; a completed one stays, so x can reopen it.
    // The choice stays on its task, not on its row; without the task it goes to the add row.
    function resync() {
        const chosen = current > addRow ? rows[current].itemId : -1
        found = found.map(task => controller.taskSnapshotById(task.itemId))
                     .filter(task => task.itemId !== undefined)
        current = 1 + found.findIndex(task => task.itemId === chosen)
    }

    function toResults() {
        if (!rows.length) {
            return
        }
        if (current === addRow && rows.length > 1) {
            current = 1
        }
        results.forceActiveFocus()
    }

    function toField() {
        quick.forceActiveFocus()
    }

    function act(row) {
        if (row === addRow) {
            quick.submit()
            return
        }
        const task = rows[row]
        if (!task) {
            return
        }
        // Like a click on a list row: the inspector where it shows, else the editor.
        if (host.inspectorActive) {
            host.inspectTask(task.itemId)
            close()
            return
        }
        edit(task)
    }

    function edit(task) {
        returnTo = null // the editor takes the focus
        close()
        host.openFullEditor(controller.taskSnapshotById(task.itemId))
    }

    function moveKey(key) {
        switch (key) {
        case Qt.Key_J:
        case Qt.Key_Down:
            current = Math.min(rows.length - 1, current + 1)
            return true
        case Qt.Key_K:
        case Qt.Key_Up:
            if (current === addRow) {
                toField()
                return true
            }
            current = current - 1
            return true
        case Qt.Key_Slash:
        case Qt.Key_Tab:
        case Qt.Key_Backtab:
            toField()
            return true
        }
        return false
    }

    // x, t and e do what they do in the list; the add row has no task for them.
    // Held down they act once: a series is open again after x, and would move on with every repeat.
    function taskKey(event) {
        const task = rows[current]
        if (!task) {
            return false
        }
        if (event.isAutoRepeat && [Qt.Key_X, Qt.Key_T, Qt.Key_E].includes(event.key)) {
            return true
        }
        switch (event.key) {
        case Qt.Key_X:
            controller.setTaskCompleted(task.itemId, !task.completed)
            break
        case Qt.Key_T:
            controller.rescheduleTask(task.itemId, "tomorrow")
            break
        case Qt.Key_E:
            edit(task)
            return true
        default:
            return false
        }
        resync()
        return true
    }

    function dueOf(task) {
        return DateTime.isValidDate(task.dueDate)
                ? CardAccess.dueText(DateTime.formatDueRowLabel(task.dueDate, task)) : ""
    }

    // What Quick Add recognised beside the title.
    function recognised() {
        const parts = [quick.whenHint]
        if (parsed.hasDue && !parsed.hasDate && !parsed.recurrence) {
            // The field leaves a time alone unsaid, for in the Agenda the column gives its day.
            parts.unshift(CardAccess.dueText(DateTime.formatDueRowLabel(parsed.due, { allDay: false })))
        }
        if (parsed.priority > 0) {
            parts.push(CardAccess.priorityText(parsed.priority))
        }
        for (const label of parsed.labels || []) {
            parts.push("#" + label)
        }
        const project = quick.writableProjects.find(p => p.collectionId === parsed.collectionId)
        if (project) {
            parts.push("@" + project.name)
        }
        return parts.filter(part => part.length > 0).join(" · ")
    }

    onAboutToShow: {
        returnTo = host.Window.activeFocusItem
        quick.text = ""
        found = []
        sameId = -1
        lastQuery = ""
        current = addRow
    }
    onVisibleChanged: {
        if (visible) {
            quick.forceActiveFocus()
        }
    }
    onClosed: {
        if (returnTo) {
            returnTo.forceActiveFocus()
        }
    }
    onCurrentChanged: {
        results.currentIndex = current
        results.positionViewAtIndex(current, ListView.Contain)
    }

    // Completing, moving and undo change the counts.
    Connections {
        target: root.visible ? root.controller : null
        ignoreUnknownSignals: true
        function onSidebarCountsChanged() { root.resync() }
    }

    contentItem: ColumnLayout {
        spacing: Design.spaceSmall

        TaskQuickAdd {
            id: quick
            Layout.fillWidth: true
            controller: root.controller
            popupHost: root.host
            collectionId: root.collectionId
            followsSidebar: root.followsSidebar
            hiddenProjects: root.hiddenProjects
            placeholderText: i18n("Add or find a task…")
            ownsEnter: true
            takesDown: true
            onParsedChanged: root.search()
            onDownPressed: root.toResults()
            onEntered: {
                if (root.typed.length) {
                    root.act(root.current)
                }
            }
            onCreated: (text, target) => {
                root.close()
                root.created(text, target)
            }
        }

        ListView {
            id: results
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: contentHeight
            visible: count > 0
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: root.rows
            keyNavigationEnabled: false
            onModelChanged: currentIndex = root.current // the style marks the current row
            Accessible.role: Accessible.List

            Keys.onPressed: function (event) {
                if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier)) {
                    return
                }
                if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                    root.act(root.current)
                    event.accepted = true
                    return
                }
                event.accepted = root.moveKey(event.key) || root.taskKey(event)
            }

            QQC2.ScrollBar.vertical: ThinScrollBar {
                view: results
            }

            delegate: QQC2.ItemDelegate {
                id: row
                required property var modelData
                required property int index
                readonly property bool adds: !modelData // the add row
                readonly property string heading: adds ? i18n("Add: %1", root.title)
                                                       : (modelData.summary || i18n("(Untitled)"))
                readonly property string detail: adds ? root.recognised()
                        : [root.dueOf(modelData), modelData.collectionName]
                              .filter(part => !!part).join(" · ")
                readonly property color textColor: highlighted ? Kirigami.Theme.highlightedTextColor
                                                               : Kirigami.Theme.textColor

                width: results.width
                highlighted: index === root.current
                onClicked: root.act(index)

                Accessible.role: Accessible.ListItem
                Accessible.name: {
                    if (!adds) {
                        return CardAccess.name(modelData, root.dueOf(modelData))
                    }
                    const parts = [heading, detail, root.exists ? i18n("Already exists") : ""]
                    return parts.filter(part => part.length > 0).join(", ")
                }
                Accessible.selected: highlighted
                Accessible.onPressAction: root.act(index)

                contentItem: RowLayout {
                    spacing: Design.spaceSmall

                    Kirigami.Icon {
                        Layout.preferredWidth: Kirigami.Units.iconSizes.small
                        Layout.preferredHeight: Kirigami.Units.iconSizes.small
                        source: row.adds ? "list-add"
                                : (row.modelData.completed ? "task-complete" : "view-calendar-tasks")
                        color: row.textColor
                    }

                    // Title and details side by side, below each other when narrow.
                    GridLayout {
                        Layout.fillWidth: true
                        columns: root.width < Kirigami.Units.gridUnit * 24 ? 1 : 2
                        columnSpacing: Design.spaceSmall
                        rowSpacing: 0

                        QQC2.Label {
                            Layout.fillWidth: true
                            text: row.heading
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            color: row.textColor
                            font.strikeout: !row.adds && row.modelData.completed === true
                        }
                        QQC2.Label {
                            Layout.maximumWidth: root.width / 2
                            visible: text.length > 0
                            text: row.detail
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            font: Kirigami.Theme.smallFont
                            color: row.textColor
                            opacity: 0.75
                        }
                        QQC2.Label {
                            Layout.columnSpan: parent.columns
                            visible: row.adds && root.exists
                            text: i18n("Already exists")
                            font: Kirigami.Theme.smallFont
                            color: row.highlighted ? row.textColor : Kirigami.Theme.neutralTextColor
                        }
                    }
                }
            }
        }

        QQC2.Label {
            Layout.fillWidth: true
            text: !root.typed.length ? i18n("Type to add a task or find one")
                  : (results.activeFocus ? i18n("j/k: move · x: complete · t: tomorrow · e: edit · /: field")
                                         : i18n("Down: results · Enter: apply · Esc: close"))
            wrapMode: Text.WordWrap
            font: Kirigami.Theme.smallFont
            color: KanteStyle.mutedTextColor
        }
    }
}
