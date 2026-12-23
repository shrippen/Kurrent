import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.20 as Kirigami
import "../colors.js" as Colors
import "../datetime.js" as DateTime
import "../editedfields.js" as EditedFields
import ".."
import "."
import "../Kante"

Item {
    id: root

    required property var controller
    property var task: ({})
    property Item popupParent: null

    signal saved
    signal cancelled
    signal openFullEditor

    readonly property int innerPad: Design.padInner

    property bool clearDueRequested: false
    /** Why Save did not close: a date the fields cannot hold. */
    // The task and the fields as they were when the editor opened (TaskController::updateTaskFull).
    property var editBase
    property var loadedFields: ({})
    property string dateError: ""
    property real openReveal: 1

    readonly property real fullHeight: editorColumn.implicitHeight + innerPad * 2
    implicitHeight: fullHeight
    height: fullHeight * openReveal
    clip: true

    Behavior on openReveal {
        enabled: !Design.reducedMotion
        NumberAnimation {
            duration: Kirigami.Units.shortDuration
            easing.type: Easing.OutCubic
        }
    }

    Component.onCompleted: loadFromTask()
    onVisibleChanged: {
        if (visible) {
            loadFromTask()
        }
    }

    function loadFromTask() {
        summaryField.text = task.summary || ""
        descriptionField.text = task.description || ""
        allDayCheck.checked = task.allDay === true
        dueDateField.text = DateTime.formatDate(task.dueDate)
        dueTimeField.text = DateTime.formatTime(task.dueDate)
        priorityPicker.priority = Colors.normalizePriority(task.priority || 0)
        labelPicker.selectedLabels = (task.categories || []).slice()
        clearDueRequested = false
        dateError = ""
        editBase = controller.editBase(task.itemId)
        loadedFields = readFields() || {}
    }

    // The fields as they stand; null and `dateError` for a date they cannot hold.
    function readFields() {
        // A date the fields cannot hold (31.02., 25:00) keeps the editor open and says so.
        var dueResult = DateTime.resolveDateFields(dueDateField.text, dueTimeField.text, allDayCheck.checked, clearDueRequested)
        if (!dueResult) {
            dateError = i18n("The due date is not a valid date. Format: %1",
                             DateTime.datePlaceholder() + (allDayCheck.checked ? "" : " " + DateTime.timePlaceholder()))
            return null
        }
        dateError = ""

        var fields = {
            "summary": summaryField.text,
            "description": descriptionField.text,
            "priority": Colors.normalizePriority(priorityPicker.priority),
            "categories": labelPicker.selectedLabels.slice(),
            "allDay": allDayCheck.checked,
            "clearDue": dueResult.clear
        }
        if (!dueResult.clear && dueResult.date) {
            fields.dueDate = dueResult.date
        }
        return fields
    }

    function save() {
        var fields = readFields()
        if (!fields) {
            return
        }
        controller.updateTaskFull(task.itemId, EditedFields.changed(fields, loadedFields), editBase)
        root.saved()
    }

    Rectangle {
        anchors.fill: parent
        radius: 3
        color: Kirigami.Theme.highlightColor
        opacity: 0.12
    }

    ColumnLayout {
        id: editorColumn
        x: root.innerPad
        y: root.innerPad
        width: Math.max(0, root.width - root.innerPad * 2)
        spacing: Design.spaceSmall

        KanteTextField {
            id: summaryField
            Layout.fillWidth: true
            placeholderText: i18n("Title")
            Keys.onReturnPressed: root.save()
            Keys.onEnterPressed: root.save()
            Keys.onEscapePressed: root.cancelled()
        }

        ScrollableTextArea {
            id: descriptionField
            Layout.fillWidth: true
            preferredLines: 3
            placeholderText: i18n("Description")
            onEscapePressed: root.cancelled()
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing

            QQC2.Label {
                text: i18n("Due")
                opacity: 0.8
            }

            DateTimeInput {
                id: dueDateField
                Layout.fillWidth: true
                mode: "date"
                popupParent: root.popupParent
                onTextEdited: root.clearDueRequested = false
                onTextChanged: {
                    if (text.length > 0 && dueTimeField.text.length === 0 && !allDayCheck.checked) {
                        allDayCheck.checked = true
                    }
                }
            }

            DateTimeInput {
                id: dueTimeField
                Layout.preferredWidth: Kirigami.Units.gridUnit * 7
                mode: "time"
                enabled: !allDayCheck.checked
                onTextEdited: root.clearDueRequested = false
            }

            QQC2.CheckBox {
                id: allDayCheck
                KanteCheckSkin { control: parent }
                text: i18n("All day")
            }

            KanteToolButton {
                icon.name: "edit-clear"
                onClicked: {
                    dueDateField.clear()
                    dueTimeField.clear()
                    root.clearDueRequested = true
                }
                QQC2.ToolTip.text: i18n("Clear due date")
                QQC2.ToolTip.visible: hovered
            }
        }

        Kirigami.InlineMessage {
            id: dateErrorMessage
            Layout.fillWidth: true
            visible: root.dateError !== ""
            type: Kirigami.MessageType.Error
            text: root.dateError
            KanteMessageSkin { message: dateErrorMessage }
        }

        PriorityPicker {
            id: priorityPicker
            Layout.fillWidth: true
            showLabel: true
        }

        LabelPicker {
            id: labelPicker
            Layout.fillWidth: true
            availableLabels: controller.availableLabels
        }

        RowLayout {
            Layout.fillWidth: true

            KanteButton {
                text: i18n("More…")
                flat: true
                onClicked: root.openFullEditor()
            }

            Item { Layout.fillWidth: true }

            KanteButton {
                text: i18n("Save")
                icon.name: "document-save"
                highlighted: true
                onClicked: root.save()
            }

            KanteButton {
                text: i18n("Cancel")
                icon.name: "dialog-cancel"
                onClicked: root.cancelled()
            }
        }
    }
}
