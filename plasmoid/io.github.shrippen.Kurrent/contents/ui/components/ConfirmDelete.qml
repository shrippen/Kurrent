import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.plasma.plasmoid
import "../Kante"

// Deletes a task, asking first when the `confirmDelete` setting says so.
QQC2.Dialog {
    id: dialog

    required property var controller
    property var taskId: -1

    function request(itemId) {
        if (!Plasmoid.configuration.confirmDelete) {
            controller.deleteTask(itemId)
            return
        }
        taskId = itemId
        open()
    }

    KanteDialogSkin { dialog: dialog }
    popupType: QQC2.Popup.Item
    modal: true
    title: i18n("Delete task?")
    standardButtons: QQC2.Dialog.Yes | QQC2.Dialog.No
    onAccepted: {
        if (taskId >= 0) {
            controller.deleteTask(taskId)
        }
        taskId = -1
    }
    onRejected: taskId = -1

    QQC2.Label {
        text: i18n("Delete this task?")
        wrapMode: Text.WordWrap
        width: Kirigami.Units.gridUnit * 16
    }
}
