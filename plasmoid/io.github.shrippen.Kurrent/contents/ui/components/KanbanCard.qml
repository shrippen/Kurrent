import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.20 as Kirigami
import org.kde.plasma.plasmoid 2.0
import io.github.shrippen.Kurrent 1.0
import "../colors.js" as Colors
import "../cardaccess.js" as CardAccess
import "../datetime.js" as DateTime
import "../dropnow.js" as DropNow
import "../taskmeta.js" as TaskMeta
import "../taps.js" as Taps
import ".."
import "../Kante"

Kirigami.AbstractCard {
    id: root

    required property TaskController controller
    required property var task
    property Item dragHost: null
    property Item kanbanView: null
    property int cardIndex: 0
    property string columnKey: ""
    // Full-editor overlay: suppress card hover under the dim.
    property bool interactionsSuspended: false
    // Dense variant for matrix cells (Swimlanes): no description / action row,
    // a plain click opens the full editor instead.
    property bool compact: false

    signal requestFullEditor(var task)

    width: parent ? parent.width : implicitWidth
    opacity: (task && task.completed ? 0.65 : (task && task.syncing ? 0.75 : 1))
    hoverEnabled: !interactionsSuspended

    property Item dragHomeParent: null
    property real grabLocalX: 0
    property real grabLocalY: 0

    Drag.keys: ["application/x-kurrent-task"]
    Drag.mimeData: {
        "application/x-kurrent-task": task ? String(task.itemId) : ""
    }
    Drag.hotSpot.x: width / 2
    Drag.hotSpot.y: Math.min(height / 2, 24)

    function syncDragPosition() {
        if (!dragHost) {
            return
        }
        var c = cardDrag.centroid.position
        var g = root.mapToGlobal(c.x, c.y)
        var local = dragHost.mapFromGlobal(g.x, g.y)
        root.x = local.x - root.Drag.hotSpot.x
        root.y = local.y - root.Drag.hotSpot.y
    }

    DragHandler {
        id: cardDrag
        enabled: !!(task && !task.completed && dragHost && kanbanView && !interactionsSuspended)
        target: null
        onActiveChanged: {
            if (!dragHost || !task || !kanbanView) {
                return
            }
            if (active) {
                kanbanView.beginKanbanCardDrag(columnKey, cardIndex)
            } else {
                if (kanbanView.kanbanDragCommitted) {
                    DropNow.drop(root)
                    root.Drag.active = false
                    if (dragHomeParent) {
                        root.parent = dragHomeParent
                        root.x = 0
                        root.y = 0
                        root.z = 0
                    }
                    dragHost.endTaskDrag()
                }
                kanbanView.endKanbanCardDrag()
            }
        }
        onCentroidChanged: {
            if (!active || !dragHost || !kanbanView) {
                return
            }
            var t = translation
            var dist = Math.sqrt(t.x * t.x + t.y * t.y)
            if (!kanbanView.kanbanDragCommitted) {
                if (dist < kanbanView.dragThreshold) {
                    return
                }
                kanbanView.commitKanbanCardDrag(root.height)
                dragHomeParent = root.parent
                root.parent = dragHost
                root.z = 10000
                root.Drag.active = true
                dragHost.beginTaskDrag(task)
            }
            syncDragPosition()
        }
    }

    // System: Kirigami card look (view background, hairline border, soft shadow) with a hover tint.
    // Kante and Kante Light: KanteCard (tint surface, cut corner) with the priority bar on top.
    background: Item {
        Kirigami.ShadowedRectangle {
            anchors.fill: parent
            visible: !KanteStyle.active
            Kirigami.Theme.colorSet: Kirigami.Theme.View
            Kirigami.Theme.inherit: false
            radius: Kirigami.Units.cornerRadius
            color: root.hovered
                   ? Qt.tint(Kirigami.Theme.backgroundColor, Design.withAlpha(Kirigami.Theme.highlightColor, 0.12))
                   : Kirigami.Theme.backgroundColor
            border.width: 1
            border.color: root.hovered || root.inspected
                          ? Kirigami.Theme.highlightColor
                          : Design.withAlpha(Kirigami.Theme.textColor, 0.15)
            shadow.size: Kirigami.Units.smallSpacing
            shadow.yOffset: 1
            shadow.color: Qt.rgba(0, 0, 0, 0.12)
        }

        KanteCard {
            anchors.fill: parent
            visible: KanteStyle.active
            color: root.hovered ? KanteStyle.sunkenColor : KanteStyle.cardColor
            borderColor: root.hovered || root.inspected ? KanteStyle.accentColor : "transparent"
            barColor: root.task && root.task.priority > 0
                      ? Design.priorityColor(root.task.priority) : "transparent"
            chamfer: root.compact ? KanteStyle.chamferSmall : KanteStyle.chamfer
        }
    }

    // A click shows the task in the inspector when it is active, otherwise opens the editor
    // (cards have no edit button, k1). Double click always opens the full editor, once
    // (taps.js: the second tap of a double click is a `tapped` too).
    function activate(tapCount) {
        var action = Taps.tapAction(tapCount, root.inspectorOn)
        if (action === "inspect") {
            root.dragHost.inspectTask(root.task.itemId)
        } else if (action === "edit") {
            root.requestFullEditor(root.task)
        }
    }
    TapHandler {
        enabled: !root.interactionsSuspended
        onTapped: {
            focusFrame.click()
            root.activate(tapCount)
        }
    }

    activeFocusOnTab: !interactionsSuspended || activeFocus // Qt refuses false while focused
    Accessible.role: Accessible.ListItem
    Accessible.name: CardAccess.name(task, DateTime.isValidDate(task.dueDate)
                                     ? CardAccess.dueText(DateTime.displayDate(task.dueDate)) : "")
    Accessible.onPressAction: activate(1)
    Keys.onReturnPressed: function(event) { CardAccess.enter(root, event) }
    Keys.onEnterPressed: function(event) { CardAccess.enter(root, event) }
    CardFocusFrame { id: focusFrame }

    readonly property bool inspectorOn: !!(dragHost && dragHost.inspectorActive)
    readonly property bool inspected: inspectorOn && task && dragHost.inspectedItemId === task.itemId

    contentItem: ColumnLayout {
        id: cardBody
        spacing: Design.spaceTiny

        // AbstractCard pins the View colour set (inherit off), so FullView's KanteScope stops at
        // the card: Kante dark on a light desktop drew near-black text. Hand the Kante colours
        // to the body again; outside Kante it follows the card's own theme.
        KanteScope { target: cardBody }

        RowLayout {
            Layout.fillWidth: true
            spacing: 2
            visible: (Plasmoid.configuration.showLabelChips !== false && (task.categories || []).length > 0)
                     || (Plasmoid.configuration.showPriorityChip !== false && task.priority > 0 && !KanteStyle.active)
                     || (Plasmoid.configuration.showRecurringIcon !== false && task.recurring)
                     || (Plasmoid.configuration.showProgressChip !== false && task.percentComplete > 0)
                     || (Plasmoid.configuration.showStatusChip !== false && (task.status || 0) !== 0)
                     || (Plasmoid.configuration.showSecrecyChip !== false && (task.secrecy || 0) > 0)
                     || (Plasmoid.configuration.showLocationChip !== false && !!(task.location && String(task.location).trim().length))
                     || (Plasmoid.configuration.showDateChip !== false && DateTime.isValidDate(task.dueDate))

            Repeater {
                model: Plasmoid.configuration.showLabelChips !== false && !KanteStyle.active ? (task.categories || []) : []
                delegate: Kirigami.Icon {
                    required property var modelData
                    source: "tag"
                    color: Design.colorForKey(modelData, "label")
                    Layout.preferredWidth: Kirigami.Units.iconSizes.small
                    Layout.preferredHeight: Kirigami.Units.iconSizes.small
                    QQC2.ToolTip.text: modelData
                    QQC2.ToolTip.visible: tagHover.hovered
                    HoverHandler { id: tagHover }
                }
            }

            // Kante / Kante Light: compact KanteChip (colour square, name as tooltip); display only.
            Repeater {
                model: Plasmoid.configuration.showLabelChips !== false && KanteStyle.active ? (task.categories || []) : []
                delegate: KanteChip {
                    required property var modelData
                    Layout.alignment: Qt.AlignVCenter
                    compact: true
                    activeFocusOnTab: false
                    text: modelData
                    chipColor: Design.colorForKey(modelData, "label")
                }
            }

            // Kante draws the priority as the card's top bar; the flag would repeat it (k4).
            Kirigami.Icon {
                visible: Plasmoid.configuration.showPriorityChip !== false && task.priority > 0 && !KanteStyle.active
                source: "flag"
                color: Design.priorityColor(task.priority)
                Layout.preferredWidth: Kirigami.Units.iconSizes.small
                Layout.preferredHeight: Kirigami.Units.iconSizes.small
            }

            Kirigami.Icon {
                visible: Plasmoid.configuration.showRecurringIcon !== false && task.recurring
                source: "media-playlist-repeat"
                Layout.preferredWidth: Kirigami.Units.iconSizes.small
                Layout.preferredHeight: Kirigami.Units.iconSizes.small
                opacity: 0.85
            }

            Kirigami.Icon {
                visible: Plasmoid.configuration.showProgressChip !== false && task.percentComplete > 0
                source: TaskMeta.progressIconForBand(task.progressBand)
                Layout.preferredWidth: Kirigami.Units.iconSizes.small
                Layout.preferredHeight: Kirigami.Units.iconSizes.small
                QQC2.ToolTip.text: i18n("Progress %1%", task.percentComplete)
                QQC2.ToolTip.visible: kbProgressHover.hovered
                HoverHandler { id: kbProgressHover }
            }

            Kirigami.Icon {
                visible: Plasmoid.configuration.showStatusChip !== false && (task.status || 0) !== 0
                source: TaskMeta.statusIconForValue(task.status)
                Layout.preferredWidth: Kirigami.Units.iconSizes.small
                Layout.preferredHeight: Kirigami.Units.iconSizes.small
                QQC2.ToolTip.text: {
                    switch (Number(task.status)) {
                    case 4: return i18n("Needs action")
                    case 6: return i18n("In process")
                    case 3: return i18n("Completed")
                    case 5: return i18n("Canceled")
                    default: return i18n("Status")
                    }
                }
                QQC2.ToolTip.visible: kbStatusHover.hovered
                HoverHandler { id: kbStatusHover }
            }

            Kirigami.Icon {
                visible: Plasmoid.configuration.showSecrecyChip !== false && (task.secrecy || 0) > 0
                source: TaskMeta.secrecyIconForValue(task.secrecy)
                Layout.preferredWidth: Kirigami.Units.iconSizes.small
                Layout.preferredHeight: Kirigami.Units.iconSizes.small
                QQC2.ToolTip.text: {
                    switch (Number(task.secrecy)) {
                    case 1: return i18n("Private")
                    case 2: return i18n("Confidential")
                    default: return i18n("Public")
                    }
                }
                QQC2.ToolTip.visible: kbSecrecyHover.hovered
                HoverHandler { id: kbSecrecyHover }
            }

            Kirigami.Icon {
                visible: Plasmoid.configuration.showLocationChip !== false
                         && !!(task.location && String(task.location).trim().length)
                source: "mark-location"
                color: Design.colorForKey(String(task.location), "location")
                Layout.preferredWidth: Kirigami.Units.iconSizes.small
                Layout.preferredHeight: Kirigami.Units.iconSizes.small
                QQC2.ToolTip.text: task.location
                QQC2.ToolTip.visible: kbLocationHover.hovered
                HoverHandler { id: kbLocationHover }
            }

            Item { Layout.fillWidth: true }

            QQC2.Label {
                visible: Plasmoid.configuration.showDateChip !== false && DateTime.isValidDate(task.dueDate)
                text: DateTime.displayDate(task.dueDate)
                opacity: 0.85
                font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                color: Kirigami.Theme.highlightColor
            }
        }

        QQC2.Label {
            Layout.fillWidth: true
            text: task.summary || i18n("(Untitled)")
            wrapMode: Text.WordWrap
            maximumLineCount: root.compact ? 3 : 0
            elide: root.compact ? Text.ElideRight : Text.ElideNone
            font.strikeout: task.completed === true
            font.bold: true
        }

        QQC2.Label {
            Layout.fillWidth: true
            visible: !root.compact && (Plasmoid.configuration.descriptionPreviewLines || 0) > 0
                     && !!(task.description && String(task.description).trim().length)
            text: task.description || ""
            opacity: 0.75
            wrapMode: Text.WordWrap
            maximumLineCount: Plasmoid.configuration.descriptionPreviewLines || 2
            elide: Text.ElideRight
            font.pixelSize: Kirigami.Theme.smallFont.pixelSize
        }

        RowLayout {
            Layout.fillWidth: true
            visible: !root.compact && (joinButton.visible || task.syncing === true)
            spacing: Design.spaceSmall

            KanteToolButton {
                id: joinButton
                visible: Plasmoid.configuration.showJoinButton !== false
                         && !!(task.joinUrl && String(task.joinUrl).length)
                icon.name: "internet-services"
                display: QQC2.AbstractButton.IconOnly
                onClicked: controller.openJoinLink(task.itemId)
                QQC2.ToolTip.text: i18n("Open / Join")
                QQC2.ToolTip.visible: hovered
            }

            Item { Layout.fillWidth: true }

            QQC2.Label {
                visible: task.syncing === true
                text: i18n("Syncing…")
                opacity: 0.65
                font.pixelSize: Kirigami.Theme.smallFont.pixelSize
            }
        }
    }
}
