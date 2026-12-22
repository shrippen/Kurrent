import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.plasmoid
import "../components"
import ".."
import "../Kante"

// The "focus" layout: one column, no sidebar, no modes.
//
//   [ add or search ............. ] undo classic settings
//   (All) (project) (project)
//   v Now 3      overdue first
//   v Soon 5
//   > Someday 2
//
// The rows come from the controller (focusRows), apart from the classic filters.
Item {
    id: view

    required property var controller
    property Item dragHost: null
    // Only for the version banner; null in tests.
    property var plasmoidRoot: null
    property bool interactionsSuspended: false
    property string hiddenProjects: ""

    // Chosen chip; -1 = All.
    property var collectionId: -1
    property var openSections: ({ now: true, soon: true, someday: false })
    // Row or header with the keyboard: "task:7", "head:soon" or "".
    property string focusKey: ""
    // Task the user just completed or deleted: when its row goes, the keyboard moves on to the
    // next one. When a row goes by itself (another device), it moves to the section's header,
    // or the next key would hit a task nobody chose.
    property var leaving: -1
    // What the classic list's shortcuts act on.
    readonly property var selectedItemId: focusKey.startsWith("task:") ? Number(focusKey.slice(5)) : -1
    readonly property alias addLine: quickAdd
    readonly property alias rowList: list

    readonly property int maxWidth: Kirigami.Units.gridUnit * 40
    readonly property var sections: [
        { id: "now", title: i18n("Now") },
        { id: "soon", title: i18n("Soon") },
        { id: "someday", title: i18n("Someday") }
    ]
    // Changes with every rebuild of the list, also for tasks the classic filters leave out.
    readonly property int revision: controller ? controller.kanbanRevision : 0

    readonly property var projects: {
        const _dep = [revision, hiddenProjects, controller ? controller.collectionModel.count : 0]
        return controller ? controller.projectChoices(-1, "enabled") : []
    }
    // The title part of the line: "call #home tomorrow" searches "call".
    readonly property string search: {
        const text = quickAdd.text.trim()
        if (!text || !controller) {
            return ""
        }
        const parsed = controller.parseQuickAdd(text, Qt.locale().name, quickAdd.writableProjects)
        return (parsed && parsed.summary) || ""
    }
    readonly property var tasks: {
        const _dep = revision
        return controller ? controller.focusRows(search, collectionId) : []
    }

    // Headers, their tasks unless collapsed, and the calm line of an empty Now.
    readonly property var rows: {
        const out = []
        for (const section of sections) {
            const own = tasks.filter(task => task.horizon === section.id)
            // A search shows its hits, also in a collapsed section.
            const open = search.length > 0 || openSections[section.id]
            out.push({ kind: "head", key: "head:" + section.id, section: section.id,
                       title: section.title, count: own.length, open: open })
            if (section.id === "now" && own.length === 0) {
                out.push({ kind: "empty", key: "empty" })
            }
            if (open) {
                own.forEach(task => out.push({ kind: "task", key: "task:" + task.itemId, task: task }))
            }
        }
        return out
    }

    // A chip whose list went away falls back to All.
    onProjectsChanged: {
        if (collectionId > 0 && !projects.some(p => p.collectionId === collectionId)) {
            collectionId = -1
        }
    }

    // A new model builds new rows: keep the scroll position and the keyboard's place.
    onRowsChanged: showRows()
    Component.onCompleted: showRows()

    function showRows() {
        const key = focusKey
        const at = indexOfKey(list.model, key)
        const pos = list.contentY - list.originY
        list.model = rows
        list.forceLayout()
        list.contentY = list.originY + Math.max(0, Math.min(pos, list.contentHeight - list.height))
        if (!key) {
            return
        }
        let next = indexOfKey(rows, key)
        if (next < 0) {
            next = Math.max(0, Math.min(at, rows.length - 1))
            while (key !== "task:" + leaving && next > 0 && rows[next].kind !== "head") {
                next--
            }
            leaving = -1
        }
        focusRow(next)
    }

    function indexOfKey(model, key) {
        return model && key ? model.findIndex(row => row.key === key) : -1
    }

    function focusRow(index) {
        list.positionViewAtIndex(index, ListView.Contain)
        const loader = list.itemAtIndex(index)
        if (loader && loader.item) {
            loader.item.forceActiveFocus()
        }
    }

    function trackFocus(key, focused) {
        if (focused) {
            focusKey = key
            if (key !== "task:" + leaving) {
                leaving = -1
            }
        } else if (focusKey === key) {
            focusKey = ""
        }
    }

    function toggleSection(id) {
        const next = Object.assign({}, openSections)
        next[id] = !next[id]
        openSections = next
    }

    // A task without a date goes to Someday: open it, or nothing seems to happen.
    // So does one that goes to another project than the chosen chip.
    function showNew(text, target) {
        if (collectionId > 0 && target !== collectionId) {
            collectionId = -1
        }
        const parsed = controller.parseQuickAdd(text, Qt.locale().name, quickAdd.writableProjects)
        if (!openSections.someday && !(parsed && parsed.hasDue)) {
            toggleSection("someday")
        }
    }

    function emptyText() {
        const kind = tasks.length === 0 && controller ? controller.emptyKind : ""
        if (kind === "loading") {
            return i18n("Connecting to Akonadi…")
        }
        if (kind === "offline") {
            return i18n("Akonadi is not running")
        }
        if (kind === "error") {
            return i18n("Could not load tasks")
        }
        return search.length > 0 ? i18n("No matching tasks") : i18n("Nothing due today")
    }

    // The names the classic list has, for the widget's shortcuts.
    function focusSearch() {
        // KRunner and D-Bus leave the words for the search field, which is this line here.
        if (controller.searchQuery) {
            quickAdd.text = controller.searchQuery
            controller.searchQuery = ""
        }
        quickAdd.forceActiveFocus()
    }

    function focusNewTask() {
        quickAdd.forceActiveFocus()
    }

    function openTask(task) {
        if (dragHost) {
            dragHost.openFullEditor(task)
        }
    }

    function openSelectedFullEditor() {
        const task = tasks.find(t => t.itemId === selectedItemId)
        if (task) {
            openTask(task)
        }
    }

    function requestDelete(itemId) {
        confirmDelete.request(itemId)
    }

    ColumnLayout {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        width: Math.min(parent.width, view.maxWidth)
        spacing: Design.spaceSmall
        visible: !firstRunCard.wanted

        VersionMismatchBanner {
            visible: !!view.plasmoidRoot && view.plasmoidRoot.backendVersionMismatch
            Layout.fillWidth: true
            widgetVersion: view.plasmoidRoot ? view.plasmoidRoot.widgetVersion : ""
            backendVersion: view.plasmoidRoot ? view.plasmoidRoot.backendVersion : ""
        }

        ConflictBanner {
            Layout.fillWidth: true
            controller: view.controller
        }

        UpdateHintLoader {
            Layout.fillWidth: true
            controller: view.controller
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Design.spaceTiny

            TaskQuickAdd {
                id: quickAdd
                objectName: "addLine"
                Layout.fillWidth: true
                controller: view.controller
                popupHost: view
                hiddenProjects: view.hiddenProjects
                collectionId: view.collectionId
                followsSidebar: false
                placeholderText: i18n("Add a task…  tomorrow 18:00 !high #tag @project")
                // Esc empties the line; an empty line leaves it to the panel popup.
                takesEscape: text.length > 0
                onCreated: (text, target) => view.showNew(text, target)
                onEscaped: Qt.callLater(() => quickAdd.text = "")
            }
            KanteToolButton {
                visible: !!view.controller && view.controller.canUndo
                icon.name: "edit-undo"
                text: view.controller ? view.controller.undoLabel : ""
                display: QQC2.AbstractButton.IconOnly
                onClicked: view.controller.undo()
                QQC2.ToolTip.text: text
                QQC2.ToolTip.visible: hovered
            }
            KanteToolButton {
                objectName: "classicButton"
                icon.name: "view-list-details"
                text: i18n("Everything in view")
                display: QQC2.AbstractButton.IconOnly
                onClicked: view.controller.storeSetting("layout", "classic")
                QQC2.ToolTip.text: text
                QQC2.ToolTip.visible: hovered
            }
            KanteToolButton {
                icon.name: "configure"
                text: i18n("Settings")
                display: QQC2.AbstractButton.IconOnly
                onClicked: Plasmoid.internalAction("configure").trigger()
                QQC2.ToolTip.text: text
                QQC2.ToolTip.visible: hovered
            }
        }

        Flow {
            Layout.fillWidth: true
            spacing: Design.spaceSmall

            KanteChip {
                objectName: "chipAll"
                text: i18n("All")
                checkable: true
                choice: true
                checked: view.collectionId <= 0
                onClicked: view.collectionId = -1
            }
            Repeater {
                model: view.projects

                KanteChip {
                    required property var modelData

                    objectName: "chip" + modelData.collectionId
                    text: modelData.name
                    chipColor: Design.colorForKey(String(modelData.collectionId))
                    checkable: true
                    choice: true
                    checked: view.collectionId === modelData.collectionId
                    onClicked: view.collectionId = modelData.collectionId
                }
            }
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            QQC2.ScrollBar.vertical: ThinScrollBar {
                view: list
            }

            delegate: Loader {
                id: slot

                required property var modelData

                width: list.width
                sourceComponent: modelData.kind === "task" ? taskRow
                        : (modelData.kind === "head" ? headRow : emptyRow)

                Component {
                    id: headRow

                    // The scope keeps the button at its own width, so the title stands left.
                    FocusScope {
                        implicitHeight: headButton.implicitHeight

                        KanteToolButton {
                            id: headButton
                            objectName: slot.modelData.key
                            focus: true
                            icon.name: slot.modelData.open ? "arrow-down" : "arrow-right"
                            text: slot.modelData.title + "  " + slot.modelData.count
                            display: QQC2.AbstractButton.TextBesideIcon
                            Accessible.checkable: true
                            Accessible.checked: slot.modelData.open
                            onClicked: view.toggleSection(slot.modelData.section)
                            onActiveFocusChanged: view.trackFocus(slot.modelData.key, activeFocus)
                        }
                    }
                }
                Component {
                    id: emptyRow

                    QQC2.Label {
                        objectName: "emptyNow"
                        text: view.emptyText()
                        padding: Design.spaceSmall
                        wrapMode: Text.WordWrap
                        color: KanteStyle.mutedTextColor
                    }
                }
                Component {
                    id: taskRow

                    FocusRow {
                        objectName: slot.modelData.key
                        controller: view.controller
                        task: slot.modelData.task
                        interactionsSuspended: view.interactionsSuspended
                        onOpenRequested: function(task) { view.openTask(task) }
                        onLeaving: view.leaving = task.itemId
                        onHoldsFocusChanged: view.trackFocus(slot.modelData.key, holdsFocus)
                    }
                }
            }
        }
    }

    ConfirmDelete {
        id: confirmDelete
        objectName: "confirmDelete"
        onRejected: view.leaving = -1
        controller: view.controller
        parent: view
        anchors.centerIn: parent
    }

    FirstRunCard {
        id: firstRunCard
        anchors.fill: parent
        controller: view.controller
    }

    ErrorToast {
        z: 10
        controller: view.controller
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: Design.panelGap
        width: Math.min(implicitWidth, parent.width - 2 * Design.panelGap)
    }
}
