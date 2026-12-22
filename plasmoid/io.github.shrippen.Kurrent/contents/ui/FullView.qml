import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import QtQuick.Window 2.15
import org.kde.plasma.plasmoid 2.0
import org.kde.kirigami 2.20 as Kirigami
import io.github.shrippen.Kurrent 1.0
import "views"
import "components"
import "colors.js" as Colors
import "." as KurrentUi
import "Kante"

Item {
    id: fullRoot

    required property Item plasmoidRoot
    readonly property var controller: plasmoidRoot.controller
    // The `layout` setting: "focus", anything else is the classic frame.
    readonly property bool focusActive: Plasmoid.configuration.layout === "focus"
    readonly property Item taskListItem: focusActive && focusLoader.item ? focusLoader.item : mainPaneHost.taskList
    readonly property alias taskList: mainPaneHost.taskList
    readonly property alias calendarView: mainPaneHost.calendarView

    clip: false
    anchors.fill: parent

    // ── Style ──
    // System (default): nothing here does anything; every colour is the Plasma colour scheme.
    // Kante: KanteScope hands the Kante palette to this item's Kirigami.Theme, so every
    // QQC2/Kirigami control below follows. Popups and the reparented editor get their own scope.
    // Translucency (Kante rule "tint, do not paint"): no ground is painted in any style, so a
    // translucent / blurred Plasma background always shows through.
    KanteScope { target: fullRoot }

    // ── Narrow layout ──
    // Below this width the sidebar would squeeze the task pane: views become tabs above the
    // pane and the sidebar opens on demand (pushes the pane while open).
    readonly property bool compactLayout: width > 0
            && width < sidebar.sidebarWidth + Kirigami.Units.gridUnit * 24
    property bool compactSidebarOpen: false
    onCompactLayoutChanged: compactSidebarOpen = false

    // Picking anything in the pushed-in sidebar closes it again.
    Connections {
        target: fullRoot.compactLayout ? controller : null
        ignoreUnknownSignals: true
        function onCurrentViewChanged() { fullRoot.compactSidebarOpen = false }
        function onSelectedCollectionIdChanged() { fullRoot.compactSidebarOpen = false }
        function onSelectedLabelChanged() { fullRoot.compactSidebarOpen = false }
        function onSelectedPriorityChanged() { fullRoot.compactSidebarOpen = false }
    }

    // ── Inspector (Direction B) ──
    // A single click on a task shows it here instead of expanding the inline editor, as long
    // as the pane is wide enough for list + inspector. Double click still opens the full editor.
    property var inspectedItemId: -1
    readonly property int inspectorWidth: Kirigami.Units.gridUnit * 17
    readonly property bool inspectorActive: KurrentUi.Design.showInspector && !compactLayout && !focusActive
            && mainPane.width >= inspectorWidth + Kirigami.Units.gridUnit * 24
    onInspectorActiveChanged: {
        if (!inspectorActive) {
            inspectedItemId = -1
        }
    }

    function inspectTask(itemId) {
        inspectedItemId = itemId
    }

    function pickView(viewId) {
        if (!controller) {
            return
        }
        sidebar.currentSidebarFolder = sidebar.folderForView(viewId)
        controller.currentView = viewId
        sidebar.clearFilterSelections()
        compactSidebarOpen = false
    }

    // Content stays inside Plasma's FrameSvg padding. Only the editor dim/card
    // reparent onto the applet container so they paint over that chrome.
    property Item overlayHost: fullRoot

    function resolveOverlayHost() {
        var p = fullRoot
        while (p) {
            if (p.isAppletContainer) {
                overlayHost = p
                return
            }
            p = p.parent
        }
        overlayHost = fullRoot
    }

    onParentChanged: resolveOverlayHost()
    Component.onCompleted: {
        resolveOverlayHost()
        plasmoidRoot.applyPopupBackground()
        initSortMenuCaches()
    }

    Connections {
        target: controller
        function onMergeConflictAvailable(fields, itemId) {
            mergeDialog.openDialog(fields)
        }
    }

    MergeConflictDialog {
        id: mergeDialog
        controller: fullRoot.controller
        overlayHost: fullRoot.overlayHost
        onAccepted: function(resolution) {
            if (controller) {
                controller.resolveMergeConflict(resolution)
            }
        }
        onDismissed: {
            if (controller) {
                controller.dismissConflict()
            }
        }
        onEditRequested: {
            // Open FullEditor with the conflict task so user can edit manually.
            if (controller && controller.conflictItemId >= 0) {
                // Build a minimal task object from the controller for the editor
                var taskObj = { itemId: controller.conflictItemId }
                fullRoot.openFullEditor(taskObj)
            } else {
                // Fallback: just advance
                mergeDialog.editorClosed()
            }
        }
    }

    readonly property var hostWindow: Window.window
    onHostWindowChanged: plasmoidRoot.applyPopupBackground()

    Timer {
        interval: 1
        running: true
        repeat: false
        onTriggered: {
            fullRoot.resolveOverlayHost()
            plasmoidRoot.applyPopupBackground()
        }
    }

    readonly property int editorMinOverallWidth: sidebar.sidebarWidth
            + Kirigami.Units.gridUnit * 48
            + KurrentUi.Design.panelGap
    readonly property bool editorCoversSidebar: focusActive || width < editorMinOverallWidth

    // Panel flyout opens narrow: views as tabs, sidebar on demand (FullView.compactLayout).
    implicitWidth: Kirigami.Units.gridUnit * (plasmoidRoot.inPanel ? 30 : 52)
    implicitHeight: Kirigami.Units.gridUnit * (plasmoidRoot.inPanel ? 36 : 40)

    Layout.minimumWidth: plasmoidRoot.inPanel ? Kirigami.Units.gridUnit * 20 : Kirigami.Units.gridUnit * 12
    Layout.minimumHeight: plasmoidRoot.inPanel ? Kirigami.Units.gridUnit * 20 : Kirigami.Units.gridUnit * 12
    Layout.preferredWidth: implicitWidth
    Layout.preferredHeight: implicitHeight
    Layout.maximumWidth: Infinity
    Layout.maximumHeight: Infinity

    // Shared drag payload while a task is being dragged
    // ({ itemId, uid, summary, parentUid, categories, collectionId }).
    property var draggingTask: null
    property string dropHint: ""
    property real dragProxyOffsetX: 0
    property real dragProxyOffsetY: 0
    property int dragCursorSize: 24
    property int dragCursorShape: Qt.ClosedHandCursor
    // Kanban and Swimlanes drag the card itself (no proxy).
    property bool useTaskDragProxy: controller && controller.mainPaneMode !== KurrentUi.Design.viewModeKanban
            && controller.mainPaneMode !== KurrentUi.Design.viewModeSwimlane

    Shortcut {
        sequence: StandardKey.Undo
        enabled: controller.canUndo
        onActivated: controller.undo()
    }
    Shortcut {
        sequences: [StandardKey.Find, "/"]
        onActivated: taskListItem.focusSearch()
    }
    Shortcut {
        sequence: "Ctrl+N"
        onActivated: taskListItem.focusNewTask()
    }
    Shortcut { sequence: "Ctrl+K"; enabled: !taskFullEditor.visible; onActivated: taskPalette.open() }
    // 1-5 pick the everyday views; the Focus layout has none.
    Instantiator {
        model: ["inbox", "today", "overdue", "tomorrow", "scheduled"]
        delegate: Shortcut {
            required property string modelData
            required property int index
            sequence: String(index + 1)
            enabled: !fullRoot.focusActive
            onActivated: controller.currentView = modelData
        }
    }
    TaskShortcuts {
        controller: fullRoot.controller
        host: fullRoot
        taskList: fullRoot.taskListItem
        suspended: taskFullEditor.visible || taskPalette.visible
        onLeaving: itemId => {
            if (focusLoader.item) {
                focusLoader.item.leaving = itemId
            }
        }
    }

    function computeDragProxyGap(cursorSize, shape) {
        return controller.dragProxyGap(cursorSize, shape)
    }

    function dragLimitRight() {
        var margin = KurrentUi.Design.spaceSmall
        var sg = Plasmoid.screenGeometry
        var cpp = controller.dragScreenLimits()
        var right = Screen.virtualX + Screen.width
        if (sg && sg.width > 0) {
            right = sg.x + sg.width
        }
        if (cpp && cpp.right > 0) {
            right = Math.min(right, cpp.right)
        }
        return right - margin
    }

    function dragLimitBottom() {
        var margin = KurrentUi.Design.spaceSmall
        var sg = Plasmoid.screenGeometry
        var ar = Plasmoid.availableScreenRect
        var cpp = controller.dragScreenLimits()
        var screenBottom = Screen.virtualY + Screen.height
        if (sg && sg.height > 0) {
            screenBottom = sg.y + sg.height
        }

        // Prefer the work area (screen minus taskbar / panels).
        var bottoms = [screenBottom]
        var desktopAvailBottom = Screen.virtualY + Screen.desktopAvailableHeight
        if (desktopAvailBottom > Screen.virtualY) {
            bottoms.push(desktopAvailBottom)
        }
        if (cpp && cpp.bottom > 0) {
            bottoms.push(cpp.bottom)
        }
        if (ar && sg && ar.height > sg.height * 0.5) {
            var localBottom = sg.y + ar.y + ar.height
            var absBottom = ar.y + ar.height
            if (localBottom > sg.y && localBottom <= screenBottom + 1) {
                bottoms.push(localBottom)
            }
            if (absBottom > sg.y && absBottom <= screenBottom + 1) {
                bottoms.push(absBottom)
            }
        }

        var bottom = bottoms[0]
        for (var i = 1; i < bottoms.length; ++i) {
            if (bottoms[i] < bottom) {
                bottom = bottoms[i]
            }
        }
        return bottom - margin
    }

    function beginTaskDrag(payload) {
        dropHint = ""
        dragCursorShape = Qt.ClosedHandCursor
        dragCursorSize = controller.systemCursorSize()
        var gap = computeDragProxyGap(dragCursorSize, dragCursorShape)
        dragProxyOffsetX = gap.x
        dragProxyOffsetY = gap.y
        draggingTask = payload
        if (useTaskDragProxy) {
            dragProxy.Drag.active = true
        }
    }

    function updateTaskDragPosition(globalX, globalY) {
        var gap = computeDragProxyGap(dragCursorSize, dragCursorShape)
        var w = dragProxy.width
        var h = dragProxy.height
        var limitRight = dragLimitRight()
        var limitBottom = dragLimitBottom()

        var off = controller.clampDragProxyOffset(globalX, globalY, gap.x, gap.y, w, h, limitRight, limitBottom)
        dragProxyOffsetX = off.x
        dragProxyOffsetY = off.y
        var local = mapFromGlobal(globalX, globalY)
        dragProxy.x = local.x + off.x
        dragProxy.y = local.y + off.y
    }

    function endTaskDrag() {
        if (useTaskDragProxy && dragProxy.Drag.active) {
            dragProxy.Drag.drop()
        }
        dragProxy.Drag.active = false
        draggingTask = null
        dropHint = ""
    }

    function setDropHint(text) {
        dropHint = text || ""
    }

    function clearDropHint(text) {
        if (!text || dropHint === text) {
            dropHint = ""
        }
    }

    function openFullEditor(taskObj) {
        taskFullEditor.task = taskObj
        taskFullEditor.open()
    }

    function openNewTaskEditor(collectionId, parsedQuickAdd) {
        var taskObj = { itemId: -1, collectionId: collectionId || -1 }

        // 1. Pre-fill from active filters so the new task matches the current view.
        if (!collectionId || collectionId <= 0) {
            var filterCol = controller.selectedCollectionId
            if (filterCol > 0) {
                taskObj.collectionId = filterCol
            }
        }
        if (controller.selectedLabel && controller.selectedLabel.length > 0) {
            taskObj.categories = [controller.selectedLabel]
        }
        if (controller.selectedPriority > 0) {
            taskObj.priority = controller.selectedPriority
        }
        if (controller.selectedStatus > 0) {
            taskObj.status = controller.selectedStatus
        }
        if (controller.selectedSecrecy > 0) {
            taskObj.secrecy = controller.selectedSecrecy
        }
        if (controller.selectedLocation && controller.selectedLocation.length > 0) {
            taskObj.location = controller.selectedLocation
        }

        // 2. QuickAdd values override filter values (user explicitly typed them).
        if (parsedQuickAdd) {
            if (parsedQuickAdd.summary && parsedQuickAdd.summary.length > 0) {
                taskObj.summary = parsedQuickAdd.summary
            }
            if (parsedQuickAdd.labels && parsedQuickAdd.labels.length > 0) {
                taskObj.categories = parsedQuickAdd.labels
            }
            if (parsedQuickAdd.priority > 0) {
                taskObj.priority = parsedQuickAdd.priority
            }
            if (parsedQuickAdd.collectionId > 0) {
                taskObj.collectionId = parsedQuickAdd.collectionId
            }
            if (parsedQuickAdd.due) {
                taskObj.dueDate = parsedQuickAdd.due
            }
            taskObj.allDay = parsedQuickAdd.allDay === true
            taskObj.recurrencePreset = parsedQuickAdd.recurrence
        }

        taskFullEditor.task = taskObj
        taskFullEditor.open()
    }

    // Labels of the sort keys (TaskLogic::sortKeyIds); which ones a level offers, and how a
    // pick changes the other levels, the controller decides.
    readonly property var sortOptions: [
        { id: "custom", label: i18n("Custom (manual)") },
        { id: "due", label: i18n("Due date") },
        { id: "dueDesc", label: i18n("Due date (latest first)") },
        { id: "start", label: i18n("Start date") },
        { id: "priority", label: i18n("Priority") },
        { id: "project", label: i18n("Project") },
        { id: "projectDesc", label: i18n("Project (Z–A)") },
        { id: "label", label: i18n("Label") },
        { id: "labelDesc", label: i18n("Label (Z–A)") },
        { id: "status", label: i18n("Status") },
        { id: "statusDesc", label: i18n("Status (reverse)") },
        { id: "secrecy", label: i18n("Secrecy") },
        { id: "secrecyDesc", label: i18n("Secrecy (reverse)") },
        { id: "location", label: i18n("Location") },
        { id: "locationDesc", label: i18n("Location (Z–A)") },
        { id: "title", label: i18n("Title A–Z") },
        { id: "titleDesc", label: i18n("Title Z–A") },
        { id: "reminder", label: i18n("Reminder first") },
        { id: "reminderDesc", label: i18n("Reminder last") },
        { id: "recurring", label: i18n("Recurring first") },
        { id: "recurringDesc", label: i18n("Recurring last") },
        { id: "progress", label: i18n("Progress %") },
        { id: "progressDesc", label: i18n("Progress % (high first)") },
        { id: "completed", label: i18n("Open first") }
    ]

    readonly property var kanbanColumnSourceOptions: [
        { id: "status", label: i18n("Status") },
        { id: "completion", label: i18n("Completion") },
        { id: "project", label: i18n("Project") },
        { id: "due", label: i18n("Due date buckets") },
        { id: "priority", label: i18n("Priority") },
        { id: "label", label: i18n("Label") },
        { id: "daysection", label: i18n("Day section") },
        { id: "secrecy", label: i18n("Secrecy") },
        { id: "column", label: i18n("Custom column (KURRENT/COLUMN)") }
    ]

    function kanbanColumnSourceLabel(source) {
        var label = kanbanColumnSourceLabelById[source]
        return label !== undefined ? label : source
    }

    // Levels and allowed keys come from the controller (TaskLogic sort rules).
    readonly property var sortKeys: controller ? controller.sortKeys : ["priority", "due", "title"]

    readonly property var viewModeOptions: [
        { id: KurrentUi.Design.viewModeList, label: i18n("List"), icon: "view-list-details" },
        { id: KurrentUi.Design.viewModeKanban, label: i18n("Kanban"), icon: "view-grid-symbolic" },
        { id: KurrentUi.Design.viewModeSwimlane, label: i18n("Swimlanes"), icon: "view-split-left-right" },
        { id: KurrentUi.Design.viewModePlan, label: i18n("Project plan"), icon: "view-pim-tasks" },
        { id: KurrentUi.Design.viewModeHeatmap, label: i18n("Heatmap"), icon: "view-statistics" },
        { id: KurrentUi.Design.viewModeCalendar, label: i18n("Agenda"), icon: "view-calendar-day" }
    ]

    function viewModeLabel(mode) {
        var label = viewModeLabelById[mode]
        return label !== undefined ? label : i18n("List")
    }

    readonly property int mainPaneIndex: {
        if (!controller) {
            return 0
        }
        switch (controller.mainPaneMode) {
        case KurrentUi.Design.viewModeKanban: return 1
        case KurrentUi.Design.viewModeSwimlane: return 2
        case KurrentUi.Design.viewModePlan: return 3
        case KurrentUi.Design.viewModeHeatmap: return 4
        case KurrentUi.Design.viewModeCalendar: return 5
        default: return 0
        }
    }

    readonly property var firstSortOptions: optionsForSortLevel(0)
    readonly property var secondSortOptions: optionsForSortLevel(1)
    readonly property var thirdSortOptions: optionsForSortLevel(2)

    readonly property var listGroupOptions: [
        { id: "none", label: i18n("None") },
        { id: "project", label: i18n("Project") },
        { id: "label", label: i18n("Label") },
        { id: "priority", label: i18n("Priority") },
        { id: "progress", label: i18n("Progress") },
        { id: "status", label: i18n("Status") },
        { id: "secrecy", label: i18n("Secrecy") },
        { id: "location", label: i18n("Location") }
    ]

    function listGroupLabel(mode) {
        var id = mode || "none"
        var label = listGroupLabelById[id]
        return label !== undefined ? label : i18n("None")
    }

    function setListGroupMode(mode) {
        mainPaneHost.requestSortFeedback()
        controller.selectListGroup(mode || "")
    }

    readonly property int mainPaneHeaderToolSize: KurrentUi.Design.mainPaneHeaderToolSize

    readonly property int viewModeToolbarExpandedWidth: KurrentUi.Design.viewModeToolbarStripWidth
    readonly property int viewModeToolbarCompactWidth: KurrentUi.Design.mainPaneHeaderToolSize

    readonly property int mainPaneHeaderToolsExpandedWidth: {
        var btn = KurrentUi.Design.mainPaneHeaderToolSize
        var s = KurrentUi.Design.spaceSmall
        var w = viewModeToolbarExpandedWidth
        if (controller && controller.mainPaneMode === KurrentUi.Design.viewModeKanban) w += btn + s
        if (controller && (controller.mainPaneMode === KurrentUi.Design.viewModeSwimlane
                || controller.mainPaneMode === KurrentUi.Design.viewModePlan)) w += btn + s // Matrix options
        if (controller && (controller.mainPaneMode === KurrentUi.Design.viewModeList
                || controller.mainPaneMode === KurrentUi.Design.viewModeKanban)) w += btn + s // Sort
        if (controller && controller.listGroupMode !== undefined
                && controller.mainPaneMode === KurrentUi.Design.viewModeList) w += btn + s
        if (controller && controller.canUndo) w += btn + s
        if (controller && controller.devBuild) w += devBuildLabelWidth + s
        if (!controller || !controller.akonadiAvailable) w += offlineLabelWidth + s
        if (controller && controller.akonadiAvailable && controller.syncingCount > 0)
                w += syncingLabelWidth + s
        return w
    }

    readonly property int mainPaneHeaderToolsCompactWidth: {
        var btn = KurrentUi.Design.mainPaneHeaderToolSize
        var s = KurrentUi.Design.spaceSmall
        var w = viewModeToolbarCompactWidth
        if (controller && controller.mainPaneMode === KurrentUi.Design.viewModeKanban) w += btn + s
        if (controller && (controller.mainPaneMode === KurrentUi.Design.viewModeSwimlane
                || controller.mainPaneMode === KurrentUi.Design.viewModePlan)) w += btn + s // Matrix options
        if (controller && (controller.mainPaneMode === KurrentUi.Design.viewModeList
                || controller.mainPaneMode === KurrentUi.Design.viewModeKanban)) w += btn + s // Sort
        if (controller && controller.listGroupMode !== undefined
                && controller.mainPaneMode === KurrentUi.Design.viewModeList) w += btn + s
        if (controller && controller.canUndo) w += btn + s
        if (controller && controller.devBuild) w += devBuildLabelWidth + s
        if (!controller || !controller.akonadiAvailable) w += offlineLabelWidth + s
        if (controller && controller.akonadiAvailable && controller.syncingCount > 0)
                w += syncingLabelWidth + s
        return w
    }

    // Measured label widths for conditional header items via hidden Text metrics.
    Text {
        id: devBuildMetrics
        visible: false
        parent: fullRoot
        text: i18n("Build") + " " + String(controller ? controller.buildNumber : 0)
        font.pixelSize: Kirigami.Theme.defaultFont.pixelSize
        font.bold: true
    }
    readonly property int devBuildLabelWidth: Math.round(devBuildMetrics.contentWidth
            + KurrentUi.Design.spaceSmall * 2)

    Text {
        id: offlineMetrics
        visible: false
        parent: fullRoot
        text: i18n("Akonadi offline")
        font.pixelSize: Kirigami.Theme.defaultFont.pixelSize
    }
    readonly property int offlineLabelWidth: Math.round(offlineMetrics.contentWidth)

    Text {
        id: syncingMetrics
        visible: false
        parent: fullRoot
        text: i18n("Syncing…")
        font.pixelSize: Kirigami.Theme.defaultFont.pixelSize
    }
    readonly property int syncingLabelWidth: Math.round(syncingMetrics.contentWidth)

    // Room for the "N open · M overdue" figures next to the title (wide header only).
    TextMetrics {
        id: headerFiguresMetrics
        text: i18n("%1 open", 9999) + " · " + i18n("%1 overdue", 999)
        font: KanteStyle.active ? KanteStyle.monoFont(Kirigami.Theme.smallFont.pointSize) : Kirigami.Theme.smallFont
    }
    readonly property int headerFiguresWidth: Math.ceil(headerFiguresMetrics.advanceWidth) + KurrentUi.Design.spaceSmall

    readonly property int mainPaneHeaderTitleMinWidth: Kirigami.Units.gridUnit * 3
    // View icon + spacing to the left of the title.
    readonly property int mainPaneHeaderLeftWidth:
            Kirigami.Units.iconSizes.smallMedium + KurrentUi.Design.spaceSmall
            + (headerBrand.visible ? headerBrand.implicitWidth + KurrentUi.Design.spaceSmall : 0)

    // Filter chips: icon-only width (no text)
    readonly property int filterChipIconSize: Kirigami.Units.iconSizes.small
    readonly property int filterChipSpacing: 2
    readonly property int filterSeparatorWidth: KurrentUi.Design.spaceSmall
    // Chip chrome around each filter icon: side padding plus the × button.
    readonly property int filterChipChrome: KurrentUi.Design.spaceTiny * 2 + filterChipIconSize + 2 + filterChipSpacing
    readonly property int filterIconOnlyWidth: {
        var n = plasmoidRoot.activeFilters ? plasmoidRoot.activeFilters.length : 0
        if (KanteStyle.active) {
            return n * (filterChipProbe.implicitWidth + filterChipSpacing * 2)
        }
        return n * (filterChipIconSize + filterChipSpacing * 2 + filterChipChrome)
    }

    // Kante: a filter chip without its name (square, icon, ×) measures the icon-only width.
    KanteChip {
        id: filterChipProbe
        visible: false
        iconName: "tag"
        removable: true
    }

    // Header filter chip: icon and colour per filter kind.
    function filterIcon(kind) {
        switch (kind) {
        case "project": return "folder"
        case "priority": return "flag"
        case "progress": return "view-list-details"
        case "status": return "view-calendar-tasks"
        case "secrecy": return "object-unlocked"
        case "location": return "mark-location"
        }
        return "tag"
    }

    function filterColor(filter) {
        if (filter.kind === "priority") {
            return KurrentUi.Design.priorityColor(filter.key)
        }
        return KurrentUi.Design.colorForKey(filter.key, filter.kind === "label" ? "label" : "project")
    }

    // Clears one sidebar filter kind (the × on a header chip).
    function clearFilter(kind) {
        if (!controller) {
            return
        }
        switch (kind) {
        case "project": controller.selectedCollectionId = -1; break
        case "label": controller.selectedLabel = ""; break
        case "priority": controller.selectedPriority = -1; break
        case "progress": controller.selectedProgressBand = ""; break
        case "status": controller.selectedStatus = -1; break
        case "secrecy": controller.selectedSecrecy = -1; break
        case "location": controller.selectedLocation = ""; break
        }
    }

    // Expand toolbar when title + filter icons + separator + expanded tools fit.
    // Filter text elides into the remaining gap; only icon-only filters remain at the threshold.
    readonly property bool viewModeToolbarExpanded:
            mainPane.width >= mainPaneHeaderLeftWidth + mainPaneHeaderTitleMinWidth
                    + filterIconOnlyWidth + filterSeparatorWidth
                    + mainPaneHeaderToolsExpandedWidth

    // Dynamic maximum width for filter text labels: 0 = icon-only.
    readonly property int availableFilterTextWidth: {
        if (!plasmoidRoot.activeFilters || plasmoidRoot.activeFilters.length === 0) {
            return 0
        }
        var toolsWidth = viewModeToolbarExpanded
                ? mainPaneHeaderToolsExpandedWidth
                : mainPaneHeaderToolsCompactWidth
        var used = mainPaneHeaderLeftWidth + mainPaneHeaderTitleMinWidth
                + filterIconOnlyWidth + filterSeparatorWidth + toolsWidth
                + (viewModeToolbarExpanded && !compactLayout ? headerFiguresWidth : 0)
        var avail = mainPane.width - used
        if (avail <= 0) return 0
        return Math.min(avail, Kirigami.Units.gridUnit * 12)
    }

    function openGroupMenu() {
        const anchor = groupButton
        if (!anchor || !anchor.visible) {
            return
        }
        var margin = KurrentUi.Design.spaceSmall
        var below = anchor.mapToItem(fullRoot, 0, anchor.height + margin)
        var buttonTop = anchor.mapToItem(fullRoot, 0, 0)
        var buttonRight = anchor.mapToItem(fullRoot, anchor.width, 0).x
        var spaceBelow = fullRoot.height - below.y - margin
        var spaceAbove = buttonTop.y - margin
        var openBelow = spaceBelow >= Kirigami.Units.gridUnit * 8 || spaceBelow >= spaceAbove
        var y = openBelow ? below.y : Math.max(margin, buttonTop.y - margin)

        groupMenu.popup(fullRoot, 0, y)
        Qt.callLater(function() {
            groupMenu.x = Math.max(margin, Math.min(buttonRight - groupMenu.width,
                                                   fullRoot.width - groupMenu.width - margin))
            if (!openBelow) {
                groupMenu.y = Math.max(margin, buttonTop.y - margin - groupMenu.height)
            }
        })
    }

    function sortKeyLabel(id) {
        if (!id || id === "none") {
            return sortKeyLabelById["none"] || i18n("None")
        }
        var label = sortKeyLabelById[id]
        return label !== undefined ? label : id
    }

    function sortModeLabel() {
        var keys = sortKeys
        var parts = [sortKeyLabel(keys[0])]
        if (keys[1] && keys[1] !== "none") {
            parts.push(sortKeyLabel(keys[1]))
        }
        if (keys[2] && keys[2] !== "none") {
            parts.push(sortKeyLabel(keys[2]))
        }
        return parts.join(" › ")
    }

    // Menu options of one level in A–Z label order, limited to what the controller allows.
    function optionsForSortLevel(level) {
        var allowed = controller ? controller.sortLevelOptions[level] : []
        var out = []
        var master = sortOptionsAlphabetical
        for (var m = 0; m < master.length; ++m) {
            if (allowed.indexOf(master[m].id) >= 0) {
                out.push(master[m])
            }
        }
        return out
    }

    function setSortLevel(level, id) {
        mainPaneHost.requestSortFeedback()
        controller.selectSortLevel(level, id)
    }

    // Wide/narrow thresholds + sort lookups (once at startup — not on each open).
    property int sortMenuWideMinWidth: 0
    property int sortMenuNarrowMinWidth: 0
    property var sortOptionLabelWidthById: ({})
    property var sortOptionsAlphabetical: []
    property var sortKeyLabelById: ({})
    property var kanbanColumnSourceLabelById: ({})
    property var viewModeLabelById: ({})
    property var listGroupLabelById: ({})

    function sortMenuLabelWidth(label) {
        sortLabelMetrics.text = label || ""
        return sortLabelMetrics.width
    }

    function initOptionLabelMaps() {
        var kanban = {}
        for (var k = 0; k < kanbanColumnSourceOptions.length; ++k) {
            kanban[kanbanColumnSourceOptions[k].id] = kanbanColumnSourceOptions[k].label
        }
        kanbanColumnSourceLabelById = kanban

        var modes = {}
        for (var v = 0; v < viewModeOptions.length; ++v) {
            modes[viewModeOptions[v].id] = viewModeOptions[v].label
        }
        viewModeLabelById = modes

        var groups = {}
        for (var g = 0; g < listGroupOptions.length; ++g) {
            groups[listGroupOptions[g].id] = listGroupOptions[g].label
        }
        listGroupLabelById = groups
    }

    function initSortMenuCaches() {
        var chrome = KurrentUi.Design.sortMenuRadioChrome
        var pad = KurrentUi.Design.spaceSmall
        var widest = 0
        var widthById = {}
        var labelById = {}
        for (var i = 0; i < sortOptions.length; ++i) {
            var opt = sortOptions[i]
            var w = sortMenuLabelWidth(opt.label)
            widthById[opt.id] = w
            labelById[opt.id] = opt.label
            widest = Math.max(widest, w)
        }
        var noneLabel = i18n("None")
        var noneW = sortMenuLabelWidth(noneLabel)
        widthById["none"] = noneW
        labelById["none"] = noneLabel
        widest = Math.max(widest, noneW)
        sortOptionLabelWidthById = widthById
        sortKeyLabelById = labelById

        var all = sortOptions.slice()
        all.push({ id: "none", label: noneLabel })
        all.sort(function(a, b) {
            return a.label.localeCompare(b.label)
        })
        sortOptionsAlphabetical = all

        var col = widest + chrome + pad
        sortMenuWideMinWidth = 3 * col + 2 * KurrentUi.Design.spaceLarge + pad * 4
        sortMenuNarrowMinWidth = widest + chrome + pad * 3

        initOptionLabelMaps()
    }

    function openSortMenu() {
        var margin = KurrentUi.Design.spaceSmall
        var maxWidth = Math.max(Kirigami.Units.gridUnit * 8, fullRoot.width - margin * 2)
        var minWide = fullRoot.sortMenuWideMinWidth
        sortMenu.useWideLayout = maxWidth >= minWide
        sortMenu.width = sortMenu.useWideLayout
                ? Math.min(maxWidth, Math.max(minWide, KurrentUi.Design.sortMenuWideMaxWidth))
                : Math.min(KurrentUi.Design.sortMenuNarrowMaxWidth,
                           Math.max(Kirigami.Units.gridUnit * 11,
                                    Math.max(fullRoot.sortMenuNarrowMinWidth, maxWidth)))

        var below = sortButton.mapToItem(fullRoot, 0, sortButton.height + margin)
        var buttonTop = sortButton.mapToItem(fullRoot, 0, 0)
        var buttonRight = sortButton.mapToItem(fullRoot, sortButton.width, 0).x
        var spaceBelow = fullRoot.height - below.y - margin
        var spaceAbove = buttonTop.y - margin
        var wantedHeight = Math.min(Kirigami.Units.gridUnit * 22, Math.max(spaceBelow, spaceAbove))
        sortMenu.height = wantedHeight
        var openBelow = spaceBelow >= Math.min(wantedHeight, Kirigami.Units.gridUnit * 10)
                        || spaceBelow >= spaceAbove

        if (openBelow) {
            sortMenu.y = below.y
            sortMenu.height = Math.min(wantedHeight, spaceBelow)
        } else {
            sortMenu.height = Math.min(wantedHeight, spaceAbove)
            sortMenu.y = Math.max(margin, buttonTop.y - margin - sortMenu.height)
        }

        sortMenu.x = Math.max(margin, Math.min(buttonRight - sortMenu.width,
                                               fullRoot.width - sortMenu.width - margin))
        sortMenu.open()
    }

    function setKanbanColumnSource(source) {
        if (!controller) {
            return
        }
        controller.selectKanbanSource(source)
    }

    function openKanbanColumnsMenu() {
        var margin = KurrentUi.Design.spaceSmall
        var below = kanbanColumnsButton.mapToItem(fullRoot, 0, kanbanColumnsButton.height + margin)
        var buttonTop = kanbanColumnsButton.mapToItem(fullRoot, 0, 0)
        var buttonRight = kanbanColumnsButton.mapToItem(fullRoot, kanbanColumnsButton.width, 0).x
        var spaceBelow = fullRoot.height - below.y - margin
        var spaceAbove = buttonTop.y - margin
        var openBelow = spaceBelow >= Kirigami.Units.gridUnit * 8 || spaceBelow >= spaceAbove
        var y = openBelow ? below.y : Math.max(margin, buttonTop.y - margin)

        kanbanColumnsMenu.popup(fullRoot, 0, y)
        Qt.callLater(function() {
            kanbanColumnsMenu.x = Math.max(margin, Math.min(buttonRight - kanbanColumnsMenu.width,
                                                          fullRoot.width - kanbanColumnsMenu.width - margin))
            if (!openBelow) {
                kanbanColumnsMenu.y = Math.max(margin, buttonTop.y - margin - kanbanColumnsMenu.height)
            }
        })
    }

    // ---- Swimlanes / Project plan options (mirrors the KCM "Views" page) --------------------
    readonly property bool matrixMode: controller
            && (controller.mainPaneMode === KurrentUi.Design.viewModeSwimlane
                || controller.mainPaneMode === KurrentUi.Design.viewModePlan)
    readonly property bool swimlaneMode: controller && controller.mainPaneMode === KurrentUi.Design.viewModeSwimlane

    readonly property var swimlaneAxisOptions: [
        { id: "project", label: i18n("Project") },
        { id: "label", label: i18n("Label") },
        { id: "priority", label: i18n("Priority") },
        { id: "parent", label: i18n("Parent task") }
    ]
    readonly property var matrixBucketOptions: [
        { id: "day", label: i18n("Day") },
        { id: "week", label: i18n("Week") },
        { id: "month", label: i18n("Month") }
    ]

    readonly property string matrixBucket: !controller ? "week"
            : (swimlaneMode ? controller.swimlaneTimeBucket : controller.planTimeBucket)
    readonly property int matrixHorizon: !controller ? 0
            : (swimlaneMode ? controller.swimlaneHorizon : controller.planHorizon)

    // Periods ahead; 0 = automatic (Swimlanes) / everything (Project plan).
    readonly property var matrixHorizonOptions: {
        var b = matrixBucket
        return b === "day" ? [0, 7, 14, 30, 60]
             : b === "month" ? [0, 3, 6, 12]
             : [0, 4, 8, 12, 26]
    }

    function matrixHorizonLabel(n) {
        if (n === 0) {
            return swimlaneMode ? i18n("Automatic") : i18n("All")
        }
        var b = matrixBucket
        return b === "day" ? i18np("%1 day", "%1 days", n)
             : b === "month" ? i18np("%1 month", "%1 months", n)
             : i18np("%1 week", "%1 weeks", n)
    }

    function setMatrixLaneAxis(axis) {
        controller.storeSetting("swimlaneLaneAxis", axis)
    }

    function setMatrixBucket(bucket) {
        controller.selectMatrixBucket(bucket)
    }

    function setMatrixHorizon(n) {
        controller.selectMatrixHorizon(n)
    }

    function openMatrixMenu() {
        var margin = KurrentUi.Design.spaceSmall
        var below = matrixOptionsButton.mapToItem(fullRoot, 0, matrixOptionsButton.height + margin)
        var buttonTop = matrixOptionsButton.mapToItem(fullRoot, 0, 0)
        var buttonRight = matrixOptionsButton.mapToItem(fullRoot, matrixOptionsButton.width, 0).x
        var spaceBelow = fullRoot.height - below.y - margin
        var spaceAbove = buttonTop.y - margin
        var openBelow = spaceBelow >= Kirigami.Units.gridUnit * 12 || spaceBelow >= spaceAbove
        var y = openBelow ? below.y : Math.max(margin, buttonTop.y - margin)

        matrixOptionsMenu.popup(fullRoot, 0, y)
        Qt.callLater(function() {
            matrixOptionsMenu.x = Math.max(margin, Math.min(buttonRight - matrixOptionsMenu.width,
                                                          fullRoot.width - matrixOptionsMenu.width - margin))
            if (!openBelow) {
                matrixOptionsMenu.y = Math.max(margin, buttonTop.y - margin - matrixOptionsMenu.height)
            }
        })
    }

    function openViewModeMenu() {
        var margin = KurrentUi.Design.spaceSmall
        var below = viewModeToolbar.compactViewModeButton.mapToItem(fullRoot, 0,
                viewModeToolbar.compactViewModeButton.height + margin)
        var buttonTop = viewModeToolbar.compactViewModeButton.mapToItem(fullRoot, 0, 0)
        var buttonRight = viewModeToolbar.compactViewModeButton.mapToItem(fullRoot,
                viewModeToolbar.compactViewModeButton.width, 0).x
        var spaceBelow = fullRoot.height - below.y - margin
        var spaceAbove = buttonTop.y - margin
        var openBelow = spaceBelow >= Kirigami.Units.gridUnit * 8 || spaceBelow >= spaceAbove
        var y = openBelow ? below.y : Math.max(margin, buttonTop.y - margin)

        viewModeMenu.popup(fullRoot, 0, y)
        Qt.callLater(function() {
            viewModeMenu.x = Math.max(margin, Math.min(buttonRight - viewModeMenu.width,
                                                       fullRoot.width - viewModeMenu.width - margin))
            if (!openBelow) {
                viewModeMenu.y = Math.max(margin, buttonTop.y - margin - viewModeMenu.height)
            }
        })
    }

    Rectangle {
        id: editorDim
        parent: fullRoot.overlayHost
        anchors.fill: parent
        z: 1999
        visible: taskFullEditor.visible
        radius: parent && parent !== fullRoot ? KurrentUi.Design.overlayHostRadius : 0
        color: Qt.rgba(0, 0, 0, KurrentUi.Design.overlayDim)

        MouseArea {
            anchors.fill: parent
            // Capture hover so FrameSvg/HoverHandler under the dim do not flash.
            hoverEnabled: true
            onClicked: taskFullEditor.reject()
        }
    }

    RowLayout {
        id: shellRow
        anchors.fill: parent
        visible: !fullRoot.focusActive
        implicitWidth: 0
        implicitHeight: 0
        spacing: KurrentUi.Design.panelGap

        // Sidebar column: Kante brand head (Kante and Kante Light), the sections, sync status.
        ColumnLayout {
            id: sidebarColumn
            visible: !fullRoot.compactLayout || fullRoot.compactSidebarOpen
            Layout.fillHeight: true
            Layout.preferredWidth: sidebar.sidebarWidth
            Layout.maximumWidth: sidebar.sidebarWidth
            spacing: 0

            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: KurrentUi.Design.spaceSmall
                Layout.bottomMargin: KurrentUi.Design.spaceSmall
                // Wide layout: the brand sits in the header instead (g4).
                visible: KanteStyle.active && fullRoot.compactLayout
                spacing: KurrentUi.Design.spaceSmall

                Kirigami.Icon {
                    Layout.preferredWidth: Kirigami.Units.iconSizes.smallMedium
                    Layout.preferredHeight: Kirigami.Units.iconSizes.smallMedium
                    source: Qt.resolvedUrl("../icons/kurrent.svg")
                    isMask: true
                    color: KanteStyle.themed ? KantePalette.brand : Kirigami.Theme.textColor
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    text: "Kurrent"
                    font: KanteStyle.titleFont(Kirigami.Theme.defaultFont.pointSize * 1.15)
                    color: KanteStyle.strongTextColor
                    elide: Text.ElideRight
                }
            }

            SidebarView {
                id: sidebar
                Layout.fillHeight: true
                controller: fullRoot.controller
                dragHost: fullRoot
                interactionsSuspended: taskFullEditor.visible
                hiddenProjects: Plasmoid.configuration.hiddenProjects || ""
                hiddenLabels: Plasmoid.configuration.hiddenLabels || ""
                hiddenLocations: Plasmoid.configuration.hiddenLocations || ""
                sidebarRowSize: Plasmoid.configuration.sidebarRowSize || "auto"
                showEmptyProjects: Plasmoid.configuration.showEmptyProjects === true
                showSidebarCounts: Plasmoid.configuration.showSidebarCounts !== false
                sectionOrder: Plasmoid.configuration.sidebarSectionOrder || "views,projects,labels,priorities,progress,status,secrecy,location"
                hiddenSections: Plasmoid.configuration.hiddenSidebarSections ?? "progress||status||secrecy||location"
                viewOrder: Plasmoid.configuration.sidebarViewOrder || ""
                hiddenViews: Plasmoid.configuration.hiddenViews || ""
            }

            // Sections this view hides, with the reason (g7).
            Repeater {
                model: sidebar.hiddenSectionReasons
                delegate: RowLayout {
                    required property string modelData
                    Layout.fillWidth: true
                    Layout.leftMargin: KurrentUi.Design.spaceSmall
                    Layout.rightMargin: KurrentUi.Design.spaceSmall
                    Layout.topMargin: KurrentUi.Design.spaceTiny
                    spacing: KurrentUi.Design.spaceTiny

                    Kirigami.Icon {
                        Layout.alignment: Qt.AlignTop
                        Layout.preferredWidth: Kirigami.Units.iconSizes.small
                        Layout.preferredHeight: Kirigami.Units.iconSizes.small
                        source: "documentinfo"
                        opacity: 0.6
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: modelData
                        wrapMode: Text.WordWrap
                        font: Kirigami.Theme.smallFont
                        color: KanteStyle.mutedTextColor
                    }
                }
            }

            // Sync status: the header only shows trouble; this line also confirms "all fine".
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: KurrentUi.Design.spaceTiny
                Layout.leftMargin: KurrentUi.Design.spaceSmall
                visible: !!controller
                spacing: KurrentUi.Design.spaceTiny

                readonly property bool online: !!controller && controller.akonadiAvailable
                readonly property int syncing: controller ? controller.syncingCount : 0

                Kirigami.Icon {
                    Layout.preferredWidth: Kirigami.Units.iconSizes.small
                    Layout.preferredHeight: Kirigami.Units.iconSizes.small
                    source: !parent.online ? "network-disconnect" : (parent.syncing > 0 ? "view-refresh" : "checkmark")
                    color: !parent.online ? Kirigami.Theme.negativeTextColor
                         : (parent.syncing > 0 ? Kirigami.Theme.neutralTextColor : Kirigami.Theme.positiveTextColor)
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    text: !parent.online ? i18n("Akonadi offline")
                        : (parent.syncing > 0 ? i18n("Syncing…") : i18n("Synced"))
                    font: KanteStyle.active ? KanteStyle.labelFont() : Kirigami.Theme.smallFont
                    color: KanteStyle.mutedTextColor
                    elide: Text.ElideRight
                }

                // "Sync now" sits with the sync state (moved from the list toolbar, l2).
                KanteToolButton {
                    icon.name: "view-refresh"
                    display: QQC2.AbstractButton.IconOnly
                    text: i18n("Sync now")
                    enabled: !!controller && !controller.loading
                    onClicked: controller.syncNow()
                    QQC2.ToolTip.text: text
                    QQC2.ToolTip.visible: hovered
                }
            }
        }

        Kirigami.Separator {
            id: sidebarSplitter
            visible: sidebarColumn.visible
            Layout.fillHeight: true
            Layout.preferredWidth: 1

            // Drag hit area: resize sidebar width (6–20 grid units), persist to config.
            MouseArea {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: Math.max(KurrentUi.Design.spaceMedium, Kirigami.Units.gridUnit)
                cursorShape: Qt.SplitHCursor
                hoverEnabled: true
                preventStealing: true
                property real pressGlobalX: 0
                property int pressUnits: 10

                onPressed: function(mouse) {
                    pressGlobalX = mapToItem(shellRow, mouse.x, 0).x
                    pressUnits = KurrentUi.Design.sidebarWidthUnits
                }
                onPositionChanged: function(mouse) {
                    if (!pressed) {
                        return
                    }
                    var x = mapToItem(shellRow, mouse.x, 0).x
                    var dx = x - pressGlobalX
                    var units = Math.round(pressUnits + dx / Kirigami.Units.gridUnit)
                    units = Math.max(6, Math.min(20, units))
                    if (units === KurrentUi.Design.sidebarWidthUnits) {
                        return
                    }
                    KurrentUi.Design.sidebarWidthUnits = units
                    controller.storeSetting("sidebarWidthUnits", units)
                }
            }
        }

        Item {
            id: mainPane
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 0
            Layout.preferredHeight: 0
            Layout.minimumHeight: 0
            Layout.maximumHeight: Infinity

            ColumnLayout {
                anchors.fill: parent
                spacing: KurrentUi.Design.spaceSmall

            ViewTabBar {
                Layout.fillWidth: true
                visible: fullRoot.compactLayout
                controller: fullRoot.controller
                views: sidebar.visiblePrimaryViewItems
                sidebarOpen: fullRoot.compactSidebarOpen
                onToggleSidebar: fullRoot.compactSidebarOpen = !fullRoot.compactSidebarOpen
                onViewPicked: function(viewId) { fullRoot.pickView(viewId) }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: KurrentUi.Design.spaceSmall

                // Kante brand in the wide header: logo, name, rule to the view title.
                RowLayout {
                    id: headerBrand
                    Layout.alignment: Qt.AlignVCenter
                    visible: KanteStyle.active && !fullRoot.compactLayout
                    spacing: KurrentUi.Design.spaceSmall

                    Kirigami.Icon {
                        Layout.preferredWidth: Kirigami.Units.iconSizes.small
                        Layout.preferredHeight: Kirigami.Units.iconSizes.small
                        source: Qt.resolvedUrl("../icons/kurrent.svg")
                        isMask: true
                        color: KanteStyle.themed ? KantePalette.brand : Kirigami.Theme.textColor
                    }
                    QQC2.Label {
                        text: "Kurrent"
                        font: KanteStyle.titleFont(Kirigami.Theme.defaultFont.pointSize)
                        color: KanteStyle.mutedTextColor
                    }
                    Rectangle {
                        Layout.preferredWidth: 1
                        Layout.preferredHeight: Kirigami.Units.iconSizes.smallMedium
                        color: KanteStyle.frameColor
                    }
                }

                Kirigami.Icon {
                    source: plasmoidRoot.activeViewIconSource()
                    width: Kirigami.Units.iconSizes.smallMedium
                    height: Kirigami.Units.iconSizes.smallMedium
                    Layout.alignment: Qt.AlignVCenter
                }

                // View title: uppercase Rajdhani in Kante and Kante Light, Kirigami heading in System.
                KanteHeading {
                    id: viewTitle
                    Layout.alignment: Qt.AlignVCenter
                    // KanteHeading draws its Rajdhani title over the hidden Kirigami text; size the
                    // item for the text that is actually drawn so it does not elide early.
                    Layout.preferredWidth: kanteDrawn ? Math.ceil(viewTitleMetrics.advanceWidth) : implicitWidth
                    level: 3
                    pageTitle: true
                    text: plasmoidRoot.activeViewTitle()
                    elide: Text.ElideRight

                    TextMetrics {
                        id: viewTitleMetrics
                        text: viewTitle.text
                        font: KanteStyle.titleFont(KanteStyle.defaultFont.pointSize * 1.3)
                    }
                }

                // "251 open · 27 overdue": figures next to the title (mono in Kante / Kante Light).
                // Only in the wide header; the narrow one has the counts on the tabs.
                RowLayout {
                    Layout.alignment: Qt.AlignVCenter
                    visible: !!controller && fullRoot.viewModeToolbarExpanded && !fullRoot.compactLayout && openCount >= 0
                    spacing: KurrentUi.Design.spaceTiny

                    readonly property int openCount: controller && controller.viewTaskCounts
                            && controller.viewTaskCounts[controller.currentView] !== undefined
                            ? controller.viewTaskCounts[controller.currentView] : -1
                    readonly property int overdueCount: controller && controller.viewTaskCounts
                            ? (controller.viewTaskCounts["overdue"] || 0) : 0
                    readonly property font figureFont: KanteStyle.active
                            ? KanteStyle.monoFont(Kirigami.Theme.smallFont.pointSize)
                            : Kirigami.Theme.smallFont

                    QQC2.Label {
                        text: i18n("%1 open", parent.openCount)
                        font: parent.figureFont
                        color: KanteStyle.mutedTextColor
                    }
                    QQC2.Label {
                        // The overdue tile shows this already.
                        visible: parent.overdueCount > 0 && controller.currentView !== "overdue"
                                 && controller.currentView !== "completed" && !viewTiles.visible
                        text: "· " + i18n("%1 overdue", parent.overdueCount)
                        font: parent.figureFont
                        color: Kirigami.Theme.negativeTextColor
                    }
                }

                // Narrow layout: overdue as a compact chip instead of the banner (n2).
                KanteToolButton {
                    id: overdueChip
                    Layout.alignment: Qt.AlignVCenter
                    readonly property int overdueCount: controller && controller.viewTaskCounts
                            ? (controller.viewTaskCounts["overdue"] || 0) : 0
                    visible: fullRoot.compactLayout && KurrentUi.Design.showOverdueBanner && overdueCount > 0
                             && controller.currentView !== "overdue" && controller.currentView !== "completed"
                    icon.name: "data-warning"
                    icon.color: Kirigami.Theme.negativeTextColor
                    text: i18n("%1 overdue", overdueCount)
                    onClicked: overdueChipMenu.popup(overdueChip, 0, overdueChip.height)

                    QQC2.Menu {
                        id: overdueChipMenu
                        KantePopupSkin { popup: overdueChipMenu }
                        QQC2.MenuItem {
                            icon.name: "go-jump-today"
                            text: i18n("Move all to today")
                            onTriggered: controller.rescheduleOverdueToToday()
                        }
                        QQC2.MenuItem {
                            icon.name: "view-filter"
                            text: i18n("Show overdue")
                            onTriggered: fullRoot.pickView("overdue")
                        }
                    }
                }

                // Active filters right of the title, separated by "|".
                // Filter text elides to icon-only when space is tight.
                RowLayout {
                    Layout.alignment: Qt.AlignVCenter
                    spacing: KurrentUi.Design.spaceSmall
                    visible: plasmoidRoot.activeFilters && plasmoidRoot.activeFilters.length > 0

                    QQC2.Label {
                        text: "|"
                        opacity: 0.4
                        Layout.alignment: Qt.AlignVCenter
                    }

                    Repeater {
                        model: KanteStyle.active ? [] : plasmoidRoot.activeFilters
                        // Active filter as a removable chip: a rounded pill. × clears just this filter.
                        delegate: Rectangle {
                            id: filterChip
                            required property var modelData
                            Layout.alignment: Qt.AlignVCenter
                            implicitWidth: filterChipRow.implicitWidth + KurrentUi.Design.spaceTiny * 2
                            implicitHeight: filterChipRow.implicitHeight + 2
                            radius: height / 2
                            color: KanteStyle.tint(Kirigami.Theme.textColor, 0.07)
                            border.width: 1
                            border.color: KanteStyle.frameColor

                            RowLayout {
                                id: filterChipRow
                                anchors.centerIn: parent
                                spacing: 2

                                Kirigami.Icon {
                                    Layout.alignment: Qt.AlignVCenter
                                    Layout.preferredWidth: fullRoot.filterChipIconSize
                                    Layout.preferredHeight: fullRoot.filterChipIconSize
                                    source: fullRoot.filterIcon(filterChip.modelData.kind)
                                    color: fullRoot.filterColor(filterChip.modelData)
                                    width: fullRoot.filterChipIconSize
                                    height: fullRoot.filterChipIconSize
                                }


                                QQC2.Label {
                                    Layout.alignment: Qt.AlignVCenter
                                    Layout.maximumWidth: fullRoot.availableFilterTextWidth
                                    text: filterChip.modelData.text
                                    opacity: 0.8
                                    elide: Text.ElideRight
                                    maximumLineCount: 1
                                }

                                QQC2.ToolButton {
                                    Layout.preferredWidth: fullRoot.filterChipIconSize + 2
                                    Layout.preferredHeight: fullRoot.filterChipIconSize + 2
                                    icon.name: "window-close"
                                    icon.width: fullRoot.filterChipIconSize - 4
                                    icon.height: fullRoot.filterChipIconSize - 4
                                    display: QQC2.AbstractButton.IconOnly
                                    padding: 0
                                    text: i18n("Remove filter")
                                    onClicked: fullRoot.clearFilter(filterChip.modelData.kind)
                                    QQC2.ToolTip.text: text
                                    QQC2.ToolTip.visible: hovered
                                }
                            }
                        }
                    }

                    // Kante / Kante Light: KanteChip; the name elides, then only square, icon and ×.
                    Repeater {
                        model: KanteStyle.active ? plasmoidRoot.activeFilters : []
                        delegate: KanteChip {
                            required property var modelData
                            Layout.alignment: Qt.AlignVCenter
                            Layout.preferredWidth: Math.min(implicitWidth,
                                                            filterChipProbe.implicitWidth + fullRoot.availableFilterTextWidth)
                            text: modelData.text
                            iconName: fullRoot.filterIcon(modelData.kind)
                            chipColor: fullRoot.filterColor(modelData)
                            removable: true
                            removeText: i18n("Remove filter %1", "%1")
                            onRemoveRequested: fullRoot.clearFilter(modelData.kind)
                        }
                    }
                }

                // List drill-down from a matrix cell: chip with the cell, click = back to the matrix.
                Rectangle {
                    id: drillChip
                    visible: controller && controller.matrixDrillActive
                    Layout.alignment: Qt.AlignVCenter
                    Layout.maximumWidth: Math.max(Kirigami.Units.gridUnit * 6, mainPane.width * 0.4)
                    implicitWidth: drillRow.implicitWidth + KurrentUi.Design.spaceSmall * 2
                    implicitHeight: Kirigami.Units.iconSizes.smallMedium + KurrentUi.Design.spaceTiny * 2
                    radius: height / 2
                    color: Qt.rgba(Kirigami.Theme.highlightColor.r, Kirigami.Theme.highlightColor.g,
                                   Kirigami.Theme.highlightColor.b, drillHover.hovered ? 0.28 : 0.16)

                    RowLayout {
                        id: drillRow
                        anchors.fill: parent
                        anchors.leftMargin: KurrentUi.Design.spaceSmall
                        anchors.rightMargin: KurrentUi.Design.spaceTiny
                        spacing: KurrentUi.Design.spaceTiny

                        Kirigami.Icon {
                            source: controller && controller.matrixDrillSource === "plan" ? "view-pim-tasks" : "view-split-left-right"
                            Layout.preferredWidth: fullRoot.filterChipIconSize
                            Layout.preferredHeight: fullRoot.filterChipIconSize
                        }
                        QQC2.Label {
                            Layout.fillWidth: true
                            text: controller ? controller.matrixDrillLabel : ""
                            elide: Text.ElideRight
                            maximumLineCount: 1
                        }
                        KanteToolButton {
                            icon.name: "dialog-close"
                            display: QQC2.AbstractButton.IconOnly
                            implicitWidth: fullRoot.filterChipIconSize + KurrentUi.Design.spaceSmall
                            implicitHeight: implicitWidth
                            padding: 0
                            onClicked: controller.clearMatrixDrilldown()
                            QQC2.ToolTip.text: i18n("Clear filter")
                            QQC2.ToolTip.visible: hovered
                        }
                    }
                    HoverHandler {
                        id: drillHover
                        cursorShape: Qt.PointingHandCursor
                    }
                    TapHandler {
                        onTapped: controller.selectMainPaneMode(controller.matrixDrillSource === "plan"
                                ? KurrentUi.Design.viewModePlan : KurrentUi.Design.viewModeSwimlane)
                    }
                    QQC2.ToolTip.text: i18n("Back to the matrix")
                    QQC2.ToolTip.visible: drillHover.hovered
                }

                Item { Layout.fillWidth: true }

                RowLayout {
                    id: headerTools
                    Layout.fillWidth: false
                    Layout.minimumWidth: implicitWidth
                    spacing: KurrentUi.Design.spaceSmall

                KanteToolButton {
                    id: undoButton
                    visible: controller.canUndo
                    Layout.alignment: Qt.AlignVCenter
                    Layout.preferredWidth: fullRoot.mainPaneHeaderToolSize
                    Layout.preferredHeight: fullRoot.mainPaneHeaderToolSize
                    Layout.minimumWidth: fullRoot.mainPaneHeaderToolSize
                    icon.name: "edit-undo"
                    display: QQC2.AbstractButton.IconOnly
                    onClicked: controller.undo()
                    QQC2.ToolTip.text: controller.undoLabel
                    QQC2.ToolTip.visible: hovered
                }

                KanteToolButton {
                    id: groupButton
                    visible: controller && controller.listGroupMode !== undefined
                            && controller.mainPaneMode === KurrentUi.Design.viewModeList
                    Layout.alignment: Qt.AlignVCenter
                    Layout.preferredWidth: fullRoot.mainPaneHeaderToolSize
                    Layout.preferredHeight: fullRoot.mainPaneHeaderToolSize
                    Layout.minimumWidth: fullRoot.mainPaneHeaderToolSize
                    icon.name: "view-list-tree"
                    display: QQC2.AbstractButton.IconOnly
                    onClicked: fullRoot.openGroupMenu()
                    QQC2.ToolTip.text: controller
                            ? i18n("Group: %1", fullRoot.listGroupLabel(controller.listGroupMode || "none"))
                            : ""
                    QQC2.ToolTip.visible: hovered
                }

                KanteToolButton {
                    id: kanbanColumnsButton
                    visible: controller && controller.mainPaneMode === KurrentUi.Design.viewModeKanban
                    Layout.alignment: Qt.AlignVCenter
                    Layout.preferredWidth: fullRoot.mainPaneHeaderToolSize
                    Layout.preferredHeight: fullRoot.mainPaneHeaderToolSize
                    Layout.minimumWidth: fullRoot.mainPaneHeaderToolSize
                    icon.name: "view-file-columns"
                    display: QQC2.AbstractButton.IconOnly
                    onClicked: fullRoot.openKanbanColumnsMenu()
                    QQC2.ToolTip.text: i18n("Kanban columns: %1", fullRoot.kanbanColumnSourceLabel(controller.kanbanColumnSource))
                    QQC2.ToolTip.visible: hovered
                }

                KanteToolButton {
                    id: matrixOptionsButton
                    visible: fullRoot.matrixMode
                    Layout.alignment: Qt.AlignVCenter
                    Layout.preferredWidth: fullRoot.mainPaneHeaderToolSize
                    Layout.preferredHeight: fullRoot.mainPaneHeaderToolSize
                    Layout.minimumWidth: fullRoot.mainPaneHeaderToolSize
                    icon.name: "view-grid"
                    display: QQC2.AbstractButton.IconOnly
                    onClicked: fullRoot.openMatrixMenu()
                    QQC2.ToolTip.text: fullRoot.swimlaneMode ? i18n("Swimlane options") : i18n("Project plan options")
                    QQC2.ToolTip.visible: hovered
                }

                KanteToolButton {
                    id: sortButton
                    visible: controller && (controller.mainPaneMode === KurrentUi.Design.viewModeList
                            || controller.mainPaneMode === KurrentUi.Design.viewModeKanban)
                    Layout.alignment: Qt.AlignVCenter
                    Layout.preferredWidth: fullRoot.mainPaneHeaderToolSize
                    Layout.preferredHeight: fullRoot.mainPaneHeaderToolSize
                    Layout.minimumWidth: fullRoot.mainPaneHeaderToolSize
                    icon.name: "view-sort"
                    display: QQC2.AbstractButton.IconOnly
                    onClicked: fullRoot.openSortMenu()
                    QQC2.ToolTip.text: i18n("Sort: %1", fullRoot.sortModeLabel())
                    QQC2.ToolTip.visible: hovered
                }

                ViewModeToolbar {
                    id: viewModeToolbar
                    Layout.alignment: Qt.AlignVCenter
                    expanded: fullRoot.viewModeToolbarExpanded
                    fullRoot: fullRoot
                    plasmoidRoot: plasmoidRoot
                    mainPaneHost: mainPaneHost
                }

                QQC2.Menu {
                    id: viewModeMenu
                    KantePopupSkin { popup: viewModeMenu }
                    parent: fullRoot
                    popupType: QQC2.Popup.Item
                    title: i18n("View mode")

                    Repeater {
                        model: fullRoot.viewModeOptions
                        delegate: QQC2.MenuItem {
                            required property var modelData
                            text: modelData.label
                            icon.name: modelData.icon
                            checkable: true
                            checked: controller.mainPaneMode === modelData.id
                            onTriggered: {
                                mainPaneHost.beginViewTransition(modelData.id)
                                controller.selectMainPaneMode(modelData.id)
                            }
                        }
                    }
                }

                QQC2.Menu {
                    id: kanbanColumnsMenu
                    KantePopupSkin { popup: kanbanColumnsMenu }
                    parent: fullRoot
                    popupType: QQC2.Popup.Item
                    title: i18n("Kanban columns")

                    Repeater {
                        model: fullRoot.kanbanColumnSourceOptions
                        delegate: QQC2.MenuItem {
                            required property var modelData
                            text: modelData.label
                            checkable: true
                            checked: controller.kanbanColumnSource === modelData.id
                            onTriggered: fullRoot.setKanbanColumnSource(modelData.id)
                        }
                    }
                }

                QQC2.Menu {
                    id: matrixOptionsMenu
                    KantePopupSkin { popup: matrixOptionsMenu }
                    parent: fullRoot
                    popupType: QQC2.Popup.Item
                    title: fullRoot.swimlaneMode ? i18n("Swimlanes") : i18n("Project plan")

                    QQC2.MenuItem {
                        visible: fullRoot.swimlaneMode
                        height: visible ? implicitHeight : 0
                        enabled: false
                        text: i18n("Rows")
                    }
                    Repeater {
                        model: fullRoot.swimlaneMode ? fullRoot.swimlaneAxisOptions : []
                        delegate: QQC2.MenuItem {
                            required property var modelData
                            text: modelData.label
                            checkable: true
                            autoExclusive: true
                            checked: controller.swimlaneLaneAxis === modelData.id
                            onTriggered: fullRoot.setMatrixLaneAxis(modelData.id)
                        }
                    }
                    QQC2.MenuSeparator { visible: fullRoot.swimlaneMode }

                    QQC2.MenuItem {
                        enabled: false
                        text: i18n("Columns")
                    }
                    Repeater {
                        model: fullRoot.matrixBucketOptions
                        delegate: QQC2.MenuItem {
                            required property var modelData
                            text: modelData.label
                            checkable: true
                            autoExclusive: true
                            checked: fullRoot.matrixBucket === modelData.id
                            onTriggered: fullRoot.setMatrixBucket(modelData.id)
                        }
                    }
                    QQC2.MenuSeparator {}

                    QQC2.MenuItem {
                        enabled: false
                        text: i18n("Look ahead")
                    }
                    Repeater {
                        model: fullRoot.matrixHorizonOptions
                        delegate: QQC2.MenuItem {
                            required property var modelData
                            text: fullRoot.matrixHorizonLabel(modelData)
                            checkable: true
                            autoExclusive: true
                            checked: fullRoot.matrixHorizon === modelData
                            onTriggered: fullRoot.setMatrixHorizon(modelData)
                        }
                    }

                    QQC2.MenuSeparator { visible: !fullRoot.swimlaneMode }
                    QQC2.MenuItem {
                        visible: !fullRoot.swimlaneMode
                        height: visible ? implicitHeight : 0
                        text: i18n("Show undated tasks")
                        checkable: true
                        checked: controller.planShowUndated
                        onTriggered: controller.storeSetting("planShowUndated", checked)
                    }
                    QQC2.MenuItem {
                        visible: !fullRoot.swimlaneMode
                        height: visible ? implicitHeight : 0
                        text: i18n("Show completed tasks")
                        checkable: true
                        checked: controller.planShowCompleted
                        onTriggered: controller.storeSetting("planShowCompleted", checked)
                    }
                }

                QQC2.Menu {
                    id: groupMenu
                    KantePopupSkin { popup: groupMenu }
                    parent: fullRoot
                    popupType: QQC2.Popup.Item
                    title: i18n("Group tasks")

                    Repeater {
                        model: fullRoot.listGroupOptions
                        delegate: QQC2.MenuItem {
                            required property var modelData
                            text: modelData.label
                            checkable: true
                            checked: (controller.listGroupMode || "none") === modelData.id
                            onTriggered: fullRoot.setListGroupMode(modelData.id)
                        }
                    }
                }

                QQC2.Label {
                    visible: controller.devBuild
                    text: i18n("Build") + " " + String(controller.buildNumber)
                    opacity: 0.85
                    font.pixelSize: Kirigami.Theme.defaultFont.pixelSize
                    font.bold: true
                    Layout.alignment: Qt.AlignVCenter
                    Layout.rightMargin: KurrentUi.Design.spaceSmall
                }

                QQC2.Label {
                    visible: !controller.akonadiAvailable
                    text: i18n("Akonadi offline")
                    color: Kirigami.Theme.negativeTextColor
                    Layout.alignment: Qt.AlignVCenter
                }

                QQC2.Label {
                    visible: controller.akonadiAvailable && controller.syncingCount > 0
                    text: i18n("Syncing…")
                    opacity: 0.85
                    Layout.alignment: Qt.AlignVCenter
                }
                }
            }

            VersionMismatchBanner {
                visible: plasmoidRoot.backendVersionMismatch
                Layout.fillWidth: true
                widgetVersion: plasmoidRoot.widgetVersion
                backendVersion: plasmoidRoot.backendVersion
            }

            // Direction B: key views as tiles (wide layout).
            ViewTiles {
                id: viewTiles
                Layout.fillWidth: true
                // The Agenda has its own date bar and shows overdue tasks itself: no tiles there.
                visible: KurrentUi.Design.showViewTiles && !fullRoot.compactLayout && !!controller
                         && controller.mainPaneMode !== KurrentUi.Design.viewModeCalendar
                controller: fullRoot.controller
                // Per view: the heatmap shows its own figures here instead of the view tiles.
                facts: !controller ? null
                     : controller.mainPaneMode === KurrentUi.Design.viewModeHeatmap ? mainPaneHost.heatmapTileFacts
                     : null
                onViewPicked: function(viewId) { fullRoot.pickView(viewId) }
            }

            OverdueBanner {
                Layout.fillWidth: true
                controller: fullRoot.controller
                suppressed: viewTiles.visible || fullRoot.compactLayout
                            || (!!controller && controller.mainPaneMode === KurrentUi.Design.viewModeCalendar)
                onShowOverdue: fullRoot.pickView("overdue")
            }

            ConflictBanner {
                Layout.fillWidth: true
                controller: fullRoot.controller
            }

            UpdateHintLoader {
                Layout.fillWidth: true
                controller: fullRoot.controller
            }

            BulkActionBar {
                Layout.fillWidth: true
                visible: Plasmoid.configuration.multiSelectEnabled === true
                controller: fullRoot.controller
            }

            // Task pane, with the inspector beside it while a task is inspected (wide layout).
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredHeight: 0
                Layout.minimumHeight: 0
                spacing: KurrentUi.Design.spaceSmall

            MainPaneHost {
                id: mainPaneHost
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredHeight: 0
                Layout.minimumHeight: 0
                controller: fullRoot.controller
                dragHost: fullRoot
                interactionsSuspended: taskFullEditor.visible
                hiddenProjects: Plasmoid.configuration.hiddenProjects || ""
                multiSelectEnabled: Plasmoid.configuration.multiSelectEnabled === true
                heatmapFactsInTiles: viewTiles.visible
                onOpenFullEditor: function(taskObj) { fullRoot.openFullEditor(taskObj) }
            }

            TaskInspector {
                Layout.fillHeight: true
                Layout.preferredWidth: fullRoot.inspectorWidth
                Layout.maximumWidth: fullRoot.inspectorWidth
                visible: fullRoot.inspectorActive && fullRoot.inspectedItemId >= 0
                controller: fullRoot.controller
                itemId: fullRoot.inspectedItemId
                onRequestFullEditor: function(taskObj) { fullRoot.openFullEditor(taskObj) }
                onCloseRequested: fullRoot.inspectedItemId = -1
            }
            }
            }

            MainPaneWidgetChrome {
                active: mainPaneHost.widgetOverlayActive
                dimBehind: mainPaneHost.widgetOverlayDim
            }
        }
    }

    Loader {
        id: focusLoader
        anchors.fill: parent
        active: fullRoot.focusActive
        sourceComponent: FocusView {
            controller: fullRoot.controller
            dragHost: fullRoot
            plasmoidRoot: fullRoot.plasmoidRoot
            interactionsSuspended: taskFullEditor.visible
            hiddenProjects: Plasmoid.configuration.hiddenProjects || ""
        }
    }

    Rectangle {
        id: dragProxy
        z: 1000
        readonly property int contentPad: KurrentUi.Design.spaceSmall
        readonly property int moveIconSize: Kirigami.Units.iconSizes.small

        width: Math.min(Math.max(proxyContent.implicitWidth + contentPad * 2,
                                 Kirigami.Units.gridUnit * 8),
                        Kirigami.Units.gridUnit * 22)
        height: proxyContent.implicitHeight + contentPad * 2
        radius: 4
        visible: Drag.active && !!fullRoot.draggingTask && fullRoot.useTaskDragProxy
        color: Kirigami.Theme.backgroundColor
        border.color: Kirigami.Theme.highlightColor
        border.width: fullRoot.dropHint !== "" ? 2 : 1
        opacity: 0.95

        Drag.keys: ["application/x-kurrent-task"]
        Drag.dragType: Drag.Internal
        Drag.supportedActions: Qt.CopyAction | Qt.MoveAction
        Drag.proposedAction: Qt.MoveAction
        Drag.hotSpot.x: -fullRoot.dragProxyOffsetX
        Drag.hotSpot.y: -fullRoot.dragProxyOffsetY
        Drag.mimeData: {
            "application/x-kurrent-task": fullRoot.draggingTask
                ? String(fullRoot.draggingTask.itemId)
                : ""
        }

        ColumnLayout {
            id: proxyContent
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: dragProxy.contentPad
            spacing: 2

            RowLayout {
                Layout.fillWidth: true
                spacing: KurrentUi.Design.spaceSmall

                Kirigami.Icon {
                    id: moveIcon
                    source: "transform-move"
                    Layout.preferredWidth: dragProxy.moveIconSize
                    Layout.preferredHeight: dragProxy.moveIconSize
                    Layout.alignment: Qt.AlignVCenter
                    width: dragProxy.moveIconSize
                    height: dragProxy.moveIconSize
                }

                Repeater {
                    model: fullRoot.draggingTask ? (fullRoot.draggingTask.categories || []) : []
                    delegate: Kirigami.Icon {
                        Layout.alignment: Qt.AlignVCenter
                        Layout.preferredWidth: Kirigami.Units.iconSizes.small
                        Layout.preferredHeight: Kirigami.Units.iconSizes.small
                        source: "tag"
                        color: KurrentUi.Design.colorForKey(String(modelData), "label")
                        width: Kirigami.Units.iconSizes.small
                        height: Kirigami.Units.iconSizes.small
                    }
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    text: fullRoot.draggingTask ? (fullRoot.draggingTask.summary || i18n("(Untitled)")) : ""
                    elide: Text.ElideRight
                    maximumLineCount: 1
                }
            }

            QQC2.Label {
                Layout.fillWidth: true
                visible: fullRoot.dropHint !== ""
                text: fullRoot.dropHint
                color: Kirigami.Theme.textColor
                opacity: 0.92
                font.pixelSize: Kirigami.Theme.defaultFont.pixelSize
                elide: Text.ElideRight
                maximumLineCount: 2
                wrapMode: Text.WordWrap
            }
        }
    }

    TextMetrics {
        id: sortLabelMetrics
        font: Kirigami.Theme.defaultFont
    }

    QQC2.Popup {
        id: sortMenu
        KantePopupSkin { popup: sortMenu }
        parent: fullRoot
        popupType: QQC2.Popup.Item
        property bool useWideLayout: false
        modal: false
        dim: false
        focus: true
        padding: KurrentUi.Design.spaceSmall
        closePolicy: QQC2.Popup.CloseOnEscape | QQC2.Popup.CloseOnPressOutside
        z: 1500

        background: Rectangle {
            color: Kirigami.Theme.backgroundColor
            border.color: Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.textColor,
                                                                  Kirigami.Theme.backgroundColor, 0.85)
            border.width: 1
            radius: KurrentUi.Design.inputRadius
        }

        contentItem: ColumnLayout {
            spacing: KurrentUi.Design.spaceSmall

            QQC2.Label {
                Layout.fillWidth: true
                text: i18n("Sort tasks")
                font.bold: true
            }

            Flickable {
                id: sortFlick
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentWidth: width
                contentHeight: sortMenu.useWideLayout ? sortWideRow.implicitHeight : sortColumn.implicitHeight
                // Same stack as the task list: WheelHandler + overshoot rebound.
                boundsBehavior: Flickable.OvershootBounds
                flickableDirection: Flickable.VerticalFlick

                function settleScrollBounds() {
                    var maxY = Math.max(0, contentHeight - height)
                    if (Math.abs(verticalOvershoot) > 0.5
                            || contentY < -0.5
                            || contentY > maxY + 0.5) {
                        returnToBounds()
                    }
                }

                onFlickEnded: settleScrollBounds()
                onMovementEnded: settleScrollBounds()
                onContentHeightChanged: Qt.callLater(settleScrollBounds)

                Kirigami.WheelHandler {
                    id: sortWheelHandler
                    target: sortFlick
                    filterMouseEvents: true
                    onWheel: function(wheel) {
                        sortWheelIdle.restart()
                    }
                }
                Timer {
                    id: sortWheelIdle
                    interval: 400
                    repeat: false
                    onTriggered: sortFlick.settleScrollBounds()
                }

                QQC2.ScrollBar.vertical: ThinScrollBar {
                    view: sortFlick
                    parent: sortFlick
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    anchors.right: parent.right
                    stepSize: sortFlick.contentHeight > 0
                            ? sortWheelHandler.verticalStepSize / sortFlick.contentHeight
                            : 0.1
                }
                QQC2.ScrollBar.horizontal: QQC2.ScrollBar {
                    policy: QQC2.ScrollBar.AlwaysOff
                }

                component SortLevelGroup: ColumnLayout {
                    property string heading
                    property var options
                    property int level
                    property string currentId
                    spacing: KurrentUi.Design.spaceTiny

                    QQC2.Label {
                        Layout.fillWidth: true
                        text: heading
                        opacity: 0.8
                        font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                    }

                    Repeater {
                        model: options
                        delegate: QQC2.RadioButton {
                            KanteCheckSkin { control: parent }
                            required property var modelData
                            Layout.fillWidth: true
                            text: modelData.label
                            autoExclusive: false
                            checked: currentId === modelData.id
                            onClicked: fullRoot.setSortLevel(level, modelData.id)
                        }
                    }
                }

                ColumnLayout {
                    id: sortColumn
                    width: sortFlick.width
                    spacing: KurrentUi.Design.spaceMedium
                    visible: !sortMenu.useWideLayout

                    SortLevelGroup {
                        Layout.fillWidth: true
                        heading: i18n("First sort")
                        options: fullRoot.firstSortOptions
                        level: 0
                        currentId: fullRoot.sortKeys[0]
                    }

                    SortLevelGroup {
                        Layout.fillWidth: true
                        heading: i18n("Second sort")
                        options: fullRoot.secondSortOptions
                        level: 1
                        currentId: fullRoot.sortKeys[1]
                    }

                    SortLevelGroup {
                        Layout.fillWidth: true
                        heading: i18n("Third sort")
                        options: fullRoot.thirdSortOptions
                        level: 2
                        currentId: fullRoot.sortKeys[2]
                        enabled: fullRoot.sortKeys[1] !== "none"
                        opacity: enabled ? 1 : 0.45
                    }
                }

                RowLayout {
                    id: sortWideRow
                    width: sortFlick.width
                    spacing: KurrentUi.Design.spaceLarge
                    visible: sortMenu.useWideLayout

                    SortLevelGroup {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.alignment: Qt.AlignTop
                        heading: i18n("First sort")
                        options: fullRoot.firstSortOptions
                        level: 0
                        currentId: fullRoot.sortKeys[0]
                    }

                    SortLevelGroup {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.alignment: Qt.AlignTop
                        heading: i18n("Second sort")
                        options: fullRoot.secondSortOptions
                        level: 1
                        currentId: fullRoot.sortKeys[1]
                    }

                    SortLevelGroup {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.alignment: Qt.AlignTop
                        heading: i18n("Third sort")
                        options: fullRoot.thirdSortOptions
                        level: 2
                        currentId: fullRoot.sortKeys[2]
                        enabled: fullRoot.sortKeys[1] !== "none"
                        opacity: enabled ? 1 : 0.45
                    }
                }
            }
        }
    }

    // Modal: the single-letter shortcuts above stay quiet while it is open.
    TaskPalette {
        id: taskPalette
        host: fullRoot
        controller: fullRoot.controller
        hiddenProjects: Plasmoid.configuration.hiddenProjects || ""
        collectionId: focusLoader.item ? focusLoader.item.collectionId : -1
        followsSidebar: !fullRoot.focusActive
        onCreated: (text, target) => {
            if (focusLoader.item) {
                focusLoader.item.showNew(text, target)
            }
        }
    }

    TaskEditorSheet {
        id: taskFullEditor
        parent: fullRoot.overlayHost
        z: 2000
        controller: fullRoot.controller
        coverSidebar: fullRoot.editorCoversSidebar
        sidebarReserve: sidebar.sidebarWidth + shellRow.spacing + 1
        hostPadLeft: (fullRoot.overlayHost && fullRoot.overlayHost !== fullRoot)
                     ? (fullRoot.overlayHost.leftPadding || 0) : 0
        hostPadTop: (fullRoot.overlayHost && fullRoot.overlayHost !== fullRoot)
                    ? (fullRoot.overlayHost.topPadding || 0) : 0
        hostPadRight: (fullRoot.overlayHost && fullRoot.overlayHost !== fullRoot)
                      ? (fullRoot.overlayHost.rightPadding || 0) : 0
        hostPadBottom: (fullRoot.overlayHost && fullRoot.overlayHost !== fullRoot)
                       ? (fullRoot.overlayHost.bottomPadding || 0) : 0
        anchors.fill: parent
        onVisibleChanged: {
            if (!visible && mergeDialog.waitingForEditor) {
                mergeDialog.editorClosed()
            }
        }
    }

    // BEGIN internal screenshots (removed by scripts/package-plasmoid.sh)
    ScreenshotRunner {
        plasmoidRoot: fullRoot.plasmoidRoot
        controller: fullRoot.controller
        fullRoot: fullRoot
        taskFullEditor: taskFullEditor
    }
    // END internal screenshots

    SmokeTest {
        id: smokeTest
        plasmoidRoot: fullRoot.plasmoidRoot
        controller: fullRoot.controller
        fullRoot: fullRoot
        taskList: taskList
        taskFullEditor: taskFullEditor
        sortMenu: sortMenu
    }
}
