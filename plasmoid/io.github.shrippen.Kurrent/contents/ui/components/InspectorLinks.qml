import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.plasmoid
import ".."
import "../Kante"

// Inspector rows for what leads out of a task: meeting link, attendees, map.
// Laid out like the property rows above them; a row only shows when the task has its value.
ColumnLayout {
    id: links

    required property var controller
    // Snapshot from taskSnapshotById.
    required property var task
    // Label column of the property rows.
    required property real labelWidth
    required property font labelFont

    readonly property bool hasLink: !!(task && task.joinUrl)
    readonly property bool hasAttendees: !!(task && task.attendees && task.attendees.length > 0)
    readonly property bool hasMap: !!(task && task.geoUrl)

    visible: hasLink || hasAttendees || hasMap
    spacing: Design.spaceSmall

    component RowLabel: QQC2.Label {
        Layout.preferredWidth: links.labelWidth
        Layout.alignment: Qt.AlignTop
        font: links.labelFont
        color: KanteStyle.mutedTextColor
    }

    RowLayout {
        visible: links.hasLink
        spacing: Design.spaceMedium

        RowLabel { text: i18n("Link") }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: Design.spaceTiny

            QQC2.Label {
                Layout.fillWidth: true
                // Or the whole URL sets the width of the inspector's column.
                Layout.preferredWidth: 0
                text: links.hasLink ? links.task.joinUrl : ""
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: KanteStyle.textColor
            }
            KanteButton {
                visible: Plasmoid.configuration.showJoinButton !== false
                Layout.maximumWidth: parent.width
                icon.name: "internet-services"
                text: i18n("Open / Join")
                onClicked: links.controller.openJoinLink(links.task.itemId)
            }
        }
    }

    RowLayout {
        visible: links.hasAttendees
        spacing: Design.spaceMedium

        RowLabel { text: i18n("Assignees") }
        QQC2.Label {
            Layout.fillWidth: true
            Layout.preferredWidth: 0
            text: links.hasAttendees ? links.task.attendees.join(", ") : ""
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            color: KanteStyle.textColor
        }
    }

    RowLayout {
        visible: links.hasMap
        spacing: Design.spaceMedium

        Item { Layout.preferredWidth: links.labelWidth }
        KanteButton {
            icon.name: "internet-services"
            text: i18n("Open map")
            onClicked: links.controller.openMapLink(links.task.itemId)
        }
        Item { Layout.fillWidth: true }
    }
}
