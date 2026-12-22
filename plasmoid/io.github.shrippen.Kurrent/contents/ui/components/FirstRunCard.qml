import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.20 as Kirigami
import org.kde.plasma.plasmoid 2.0
import ".."
import "../Kante"
import "../focus.js" as Focus

// First run: Akonadi answers, but has no task list. Says what is missing and what to do,
// in every view mode. The lists appear by themselves once a calendar is added.
Item {
    id: root

    required property var controller

    // The count too: emptyKind lags behind a list that was just filled from the cache.
    readonly property bool wanted: !!controller && controller.emptyKind === "no-collections"
                                   && controller.collectionModel.count === 0
    // "Merkuro" / "KOrganizer", empty if neither is found (a Flatpak is not). Looked up again each time.
    readonly property string appName: wanted ? controller.taskAppName() : ""
    readonly property var steps: [
        i18n("Open the calendar app."),
        i18n("Add a calendar or account there."),
        i18n("Come back: the lists appear by themselves.")
    ]

    // The frame in use (main.xml `layout`); anything unknown is the classic one.
    property string layoutId: Plasmoid.configuration.layout === "focus" ? "focus" : "classic"
    readonly property var layoutChoices: [
        { id: "classic", label: i18n("Everything in view") },
        { id: "focus", label: i18n("Only what is due now") }
    ]

    visible: wanted
    implicitHeight: column.implicitHeight + Design.spaceLarge * 4

    // A desktop widget may be lower than the card.
    Flickable {
        id: view
        objectName: "scroller"
        anchors.fill: parent
        contentWidth: width
        contentHeight: Math.max(height, root.implicitHeight)
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        QQC2.ScrollBar.vertical: QQC2.ScrollBar {}

        // Follow the keyboard to a button below the edge.
        readonly property Item focused: root.visible ? root.Window.activeFocusItem : null
        onFocusedChanged: {
            if (!focused || !Focus.inside(focused, column)) {
                return
            }
            const top = focused.mapToItem(contentItem, 0, 0).y
            contentY = Math.max(0, Math.min(top, Math.max(contentY, top + focused.height - height)))
        }

        Item {
            width: view.contentWidth
            height: view.contentHeight

            // Card surface: Kante's cut card, else the Plasma one.
            KanteCard {
                visible: KanteStyle.active
                anchors.fill: column
                anchors.margins: -Design.spaceLarge
                color: KanteStyle.cardColor
                barColor: KanteStyle.accentColor
            }
            Kirigami.AbstractCard {
                visible: !KanteStyle.active
                anchors.fill: column
                anchors.margins: -Design.spaceLarge
            }

            ColumnLayout {
                id: column
                anchors.centerIn: parent
                width: Math.max(0, Math.min(parent.width - Design.spaceLarge * 4, Kirigami.Units.gridUnit * 28))
                spacing: Design.spaceMedium

                QQC2.Label {
                    Layout.fillWidth: true
                    text: i18n("No task lists")
                    font: KanteStyle.titleFont(Kirigami.Theme.defaultFont.pointSize * 1.6)
                    color: KanteStyle.strongTextColor
                    wrapMode: Text.WordWrap
                }
                QQC2.Label {
                    Layout.fillWidth: true
                    text: i18n("Kurrent needs a calendar that can hold tasks; it has no login of its own.")
                    wrapMode: Text.WordWrap
                }
                QQC2.Label {
                    objectName: "noAppHint"
                    visible: root.appName.length === 0
                    Layout.fillWidth: true
                    text: i18n("Neither Merkuro nor KOrganizer was found; install one of them first.")
                    wrapMode: Text.WordWrap
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: Design.spaceSmall

                    Repeater {
                        model: root.steps

                        RowLayout {
                            required property int index
                            required property string modelData

                            Layout.fillWidth: true
                            spacing: Design.spaceSmall

                            QQC2.Label {
                                Layout.alignment: Qt.AlignTop
                                text: (parent.index + 1) + "."
                                color: KanteStyle.mutedTextColor
                            }
                            QQC2.Label {
                                Layout.fillWidth: true
                                text: parent.modelData
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                }

                Flow {
                    Layout.fillWidth: true
                    spacing: Design.spaceSmall

                    KanteButton {
                        objectName: "openAppButton"
                        visible: root.appName.length > 0
                        icon.name: "view-calendar-tasks"
                        text: i18n("Open %1", root.appName)
                        emphasis: KanteButton.Emphasis.Primary
                        onClicked: root.controller.launchTaskApp()
                    }
                    KanteButton {
                        objectName: "checkAgainButton"
                        icon.name: "view-refresh"
                        text: i18n("Check again")
                        onClicked: root.controller.refresh()
                    }
                }

                // The layout can be picked before the first list exists.
                QQC2.Label {
                    Layout.fillWidth: true
                    Layout.topMargin: Design.spaceMedium
                    text: i18n("How do you work?")
                    wrapMode: Text.WordWrap
                }

                Flow {
                    Layout.fillWidth: true
                    spacing: Design.spaceSmall

                    Repeater {
                        model: root.layoutChoices

                        KanteButton {
                            required property var modelData
                            readonly property bool current: root.layoutId === modelData.id

                            objectName: modelData.id + "LayoutButton"
                            icon.name: current ? "checkmark" : ""
                            text: modelData.label
                            Accessible.checkable: true
                            Accessible.checked: current
                            onClicked: root.controller.storeSetting("layout", modelData.id)
                        }
                    }
                }
            }
        }
    }
}
