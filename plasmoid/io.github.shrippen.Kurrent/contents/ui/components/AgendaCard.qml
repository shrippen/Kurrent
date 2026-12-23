import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.20 as Kirigami
import io.github.shrippen.Kurrent 1.0
import ".."
import "../Kante"
import "../taps.js" as Taps
import "../cardaccess.js" as CardAccess
import "../datetime.js" as DateTime
import "../daymath.js" as DayMath

// A task as a dense card for narrow week columns: project as colour edge, the title up to
// three lines (with its time when it has a block), then labels and priority. With `showDate`
// it names the due day (the overdue tray). Drag it onto a day; a click shows it in the
// inspector (when on), otherwise opens the editor.
Rectangle {
    id: card

    required property TaskController controller
    required property var task
    property Item dragHost: null
    property bool interactionsSuspended: false
    property bool showDate: false

    readonly property bool inspected: !!(dragHost && dragHost.inspectorActive && dragHost.inspectedItemId === task.itemId)
    readonly property color projectColor: Design.colorForKey(String(task.collectionId))

    implicitHeight: body.implicitHeight + Design.spaceSmall * 2
    radius: Design.radius
    color: inspected ? KanteStyle.selectionColor : (hover.hovered ? KanteStyle.sunkenColor : KanteStyle.cardColor)
    border.width: inspected ? KanteStyle.borderWidth : 0
    border.color: KanteStyle.accentColor
    opacity: task.completed ? KanteStyle.doneOpacity : 1

    QQC2.ToolTip.text: (task.summary || i18n("(Untitled)")) + (task.collectionName ? " · " + task.collectionName : "")
    QQC2.ToolTip.visible: hover.hovered && titleLabel.cut
    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay


    Rectangle {
        width: KanteStyle.edgeWidth
        height: parent.height
        radius: KanteStyle.edgeRadius
        color: card.projectColor
    }

    RowLayout {
        id: body
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: Design.spaceSmall
        anchors.leftMargin: Design.spaceSmall + KanteStyle.edgeWidth
        spacing: Design.spaceTiny

        QQC2.CheckBox {
            Layout.alignment: Qt.AlignTop
            Layout.preferredWidth: implicitIndicatorWidth
            padding: 0
            checked: card.task.completed
            Accessible.name: i18n("Mark as done")
            enabled: !card.interactionsSuspended
            onToggled: card.controller.setTaskCompleted(card.task.itemId, checked)
            QQC2.ToolTip.text: card.task.completed ? i18n("Mark as not done") : i18n("Mark as done")
            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: Design.spaceTiny

            AgendaTitleLabel {
                id: titleLabel
                fullText: (card.task.start !== undefined ? DayMath.clockOfMinute(card.task.start) + "  " : "") + (card.task.summary || i18n("(Untitled)"))
                Layout.fillWidth: true
                maximumLineCount: 3
                elide: Text.ElideRight
                font.strikeout: card.task.completed
            }

            Flow {
                Layout.fillWidth: true
                spacing: Design.spaceTiny
                visible: card.showDate || (card.task.categories && card.task.categories.length > 0) || card.task.priority > 0
                QQC2.Label {
                    visible: card.showDate && !!card.task.dueDate
                    text: card.task.dueDate ? Qt.locale().toString(new Date(card.task.dueDate), DateTime.weekdayNumericFormat()) : ""
                    color: KanteStyle.negativeTextColor
                    font: Kirigami.Theme.smallFont
                }
                Repeater {
                    model: KanteStyle.active ? [] : (card.task.categories || [])
                    delegate: Kirigami.Icon {
                        required property string modelData
                        source: "tag"
                        color: Design.colorForKey(modelData, "label")
                        implicitWidth: Kirigami.Units.iconSizes.small
                        implicitHeight: Kirigami.Units.iconSizes.small
                        QQC2.ToolTip.text: modelData
                        QQC2.ToolTip.visible: tagHover.hovered
                        QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                        HoverHandler { id: tagHover; enabled: !card.interactionsSuspended }
                    }
                }
                Repeater {
                    model: KanteStyle.active ? (card.task.categories || []) : []
                    delegate: KanteChip {
                        required property string modelData
                        compact: true
                        activeFocusOnTab: false
                        text: modelData
                        chipColor: Design.colorForKey(modelData, "label")
                    }
                }
                Kirigami.Icon {
                    visible: card.task.priority > 0
                    source: "flag"
                    color: Design.priorityColor(card.task.priority)
                    implicitWidth: Kirigami.Units.iconSizes.small
                    implicitHeight: Kirigami.Units.iconSizes.small
                }
            }
        }
    }

    HoverHandler {
        id: hover
        enabled: !card.interactionsSuspended
    }

    function activate(tapCount) {
        if (!card.dragHost) {
            return
        }
        var action = Taps.tapAction(tapCount, !!card.dragHost.inspectorActive)
        if (action === "inspect") {
            card.dragHost.inspectTask(card.task.itemId)
        } else if (action === "edit" && card.dragHost.openFullEditor) {
            card.dragHost.openFullEditor(card.controller.taskSnapshotById(card.task.itemId))
        }
    }
    TapHandler {
        enabled: !card.interactionsSuspended
        onTapped: {
            focusFrame.click()
            card.activate(tapCount)
        }
    }

    // Spoken with the block's time and the due day, which the week column only shows around it.
    function spokenWhen() {
        var clock = task.start !== undefined ? DayMath.clockOfMinute(task.start) : ""
        var due = DateTime.isValidDate(task.dueDate)
                ? CardAccess.dueText(Qt.locale().toString(new Date(task.dueDate), DateTime.weekdayNumericFormat())) : ""
        return [clock, due].filter(Boolean).join(", ")
    }
    activeFocusOnTab: !interactionsSuspended || activeFocus // Qt refuses false while focused
    Accessible.role: Accessible.ListItem
    Accessible.name: CardAccess.name(task, spokenWhen())
    Accessible.onPressAction: activate(1)
    Keys.onReturnPressed: function(event) { CardAccess.enter(card, event) }
    Keys.onEnterPressed: function(event) { CardAccess.enter(card, event) }
    CardFocusFrame { id: focusFrame }

    AgendaTaskDrag {
        task: card.task
        dragHost: card.dragHost
        suspended: card.interactionsSuspended
    }
}
