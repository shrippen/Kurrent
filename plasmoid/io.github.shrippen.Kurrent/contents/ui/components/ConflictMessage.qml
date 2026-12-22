import QtQuick
import org.kde.kirigami as Kirigami
import "../Kante"

// The server changed the task while it was being edited: reload or keep going.
Kirigami.InlineMessage {
    id: message

    required property var controller

    visible: !!controller && controller.conflictItemId >= 0
    type: Kirigami.MessageType.Warning
    text: i18n("This task was changed on the server. Reload to discard your edit.")
    KanteMessageSkin { message: message }
    actions: [
        Kirigami.Action {
            text: i18n("Reload")
            onTriggered: message.controller.reloadTask(message.controller.conflictItemId)
        },
        Kirigami.Action {
            text: i18n("Dismiss")
            onTriggered: message.controller.dismissConflict()
        }
    ]
}
