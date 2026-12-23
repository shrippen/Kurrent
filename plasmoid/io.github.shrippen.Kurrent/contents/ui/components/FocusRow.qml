import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.plasmoid
import "../cardaccess.js" as CardAccess
import "../datetime.js" as DateTime
import "../focus.js" as Focus
import ".."
import "../Kante"

// One open task of the Focus layout: check box, title, project, how late, due, reschedule.
// TaskDelegate is not used: it hides the project behind the sidebar's selection and drags.
Item {
    id: row

    required property var controller
    required property var task
    // Full editor open: rows behind it take no focus.
    property bool interactionsSuspended: false

    signal openRequested(var task)
    /** The user ticks the task off here, so its row is about to go. */
    signal leaving()

    // The keyboard is on the row or on a button in it.
    readonly property bool holdsFocus: Focus.inside(Window.activeFocusItem, row)

    readonly property bool awaitingAkonadi: task.syncing === true || task.pendingDelete === true
    readonly property string dueLabel: !DateTime.isValidDate(task.dueDate) ? ""
            : DateTime.formatDueRowLabel(task.dueDate, {
                relativeDates: Plasmoid.configuration.relativeDates !== false,
                showTime: Plasmoid.configuration.showTimeOnRow !== false,
                allDay: task.allDay === true,
                today: i18n("Today"),
                tomorrow: i18n("Tomorrow"),
                yesterday: i18n("Yesterday")
            })
    readonly property font figureFont: KanteStyle.active
            ? KanteStyle.monoFont(Kirigami.Theme.smallFont.pointSize) : Kirigami.Theme.smallFont

    // A click, or Enter on the focused row.
    function activate(tapCount, modifiers) {
        openRequested(task)
    }

    function openRescheduleMenu() {
        rescheduleMenu.createObject(row).popup()
    }

    implicitHeight: content.implicitHeight + Design.taskRowPad * 2
    activeFocusOnTab: !interactionsSuspended || activeFocus // Qt refuses false while focused
    Accessible.role: Accessible.ListItem
    Accessible.name: CardAccess.name(task, CardAccess.dueText(dueLabel))
    Accessible.onPressAction: activate(1, Qt.NoModifier)
    Keys.onReturnPressed: function(event) { CardAccess.enter(row, event) }
    Keys.onEnterPressed: function(event) { CardAccess.enter(row, event) }
    Keys.onMenuPressed: openRescheduleMenu()
    CardFocusFrame {}

    Rectangle {
        anchors.fill: parent
        radius: Design.radius
        color: Kirigami.Theme.highlightColor
        opacity: 0.12
        visible: hover.hovered && !row.interactionsSuspended && !Design.reducedMotion
    }

    HoverHandler {
        id: hover
    }

    Component {
        id: rescheduleMenu
        RescheduleMenu {
            controller: row.controller
            itemId: row.task.itemId
            enabled: !row.awaitingAkonadi
        }
    }

    RowLayout {
        id: content
        x: Design.taskRowPad
        y: Design.taskRowPad
        width: row.width - Design.taskRowPad * 2
        spacing: Design.taskRowPad

        QQC2.CheckBox {
            id: check
            objectName: "check"
            checked: row.task.completed === true
            enabled: !row.awaitingAkonadi
            Accessible.name: i18n("Mark as done")
            KanteCheckSkin { control: check }

            // Modifiers of the click or key that toggles ("tick off only with Shift or Ctrl").
            property int modifiers: Qt.NoModifier
            PointHandler {
                onActiveChanged: {
                    if (active) {
                        check.modifiers = point.modifiers
                    }
                }
            }
            Keys.onPressed: function(event) {
                check.modifiers = event.modifiers
                event.accepted = false
            }

            onToggled: {
                const held = modifiers & (Qt.ShiftModifier | Qt.ControlModifier)
                if (Plasmoid.configuration.completeNeedsModifier === true && !held) {
                    checked = false
                    return
                }
                row.leaving()
                row.controller.setTaskCompleted(row.task.itemId, checked)
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: Design.spaceTiny
            opacity: row.awaitingAkonadi ? 0.6 : 1

            TapHandler {
                acceptedButtons: Qt.LeftButton
                onTapped: row.activate(tapCount, point.modifiers)
            }
            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: row.openRescheduleMenu()
            }

            QQC2.Label {
                objectName: "title"
                Layout.fillWidth: true
                text: row.task.summary || i18n("(Untitled)")
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                elide: Text.ElideRight
                maximumLineCount: 3
            }

            // Project, how late, and when: wraps in a narrow widget.
            Flow {
                Layout.fillWidth: true
                spacing: Design.spaceSmall

                Row {
                    visible: !!row.task.collectionName
                    spacing: Design.spaceTiny

                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.round(Kirigami.Units.gridUnit * 0.5)
                        height: width
                        color: Design.colorForKey(String(row.task.collectionId))
                    }
                    QQC2.Label {
                        text: row.task.collectionName || ""
                        textFormat: Text.PlainText
                        font: row.figureFont
                        color: KanteStyle.mutedTextColor
                    }
                }
                QQC2.Label {
                    objectName: "overdue"
                    visible: row.task.overdueDays > 0
                    text: i18np("%1 day overdue", "%1 days overdue", row.task.overdueDays)
                    font: row.figureFont
                    color: Kirigami.Theme.negativeTextColor
                }
                QQC2.Label {
                    visible: row.dueLabel.length > 0
                    text: row.dueLabel
                    textFormat: Text.PlainText
                    font: row.figureFont
                    color: KanteStyle.mutedTextColor
                }
            }
        }

        KanteToolButton {
            icon.name: "view-calendar"
            text: i18n("Reschedule")
            display: QQC2.AbstractButton.IconOnly
            enabled: !row.awaitingAkonadi
            onClicked: row.openRescheduleMenu()
            QQC2.ToolTip.text: text
            QQC2.ToolTip.visible: hovered
        }
    }
}
