import QtQuick
import org.kde.kirigami as Kirigami
import "../Kante"

// The server changed the task being edited: reload it or keep the edit.
Kirigami.InlineMessage {
    id: banner

    required property var controller

    visible: controller.conflictItemId >= 0
    type: Kirigami.MessageType.Warning
    text: i18n("This task was changed on the server. Reload to discard your edit.")
    KanteMessageSkin { message: banner }
    actions: [
        Kirigami.Action {
            text: i18n("Reload")
            onTriggered: banner.controller.reloadTask(banner.controller.conflictItemId)
        },
        Kirigami.Action {
            text: i18n("Dismiss")
            onTriggered: banner.controller.dismissConflict()
        }
    ]
}
