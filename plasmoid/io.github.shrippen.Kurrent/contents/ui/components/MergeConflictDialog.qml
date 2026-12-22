import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.components as PC3
import "../colors.js" as Colors
import "../datetime.js" as DateTime
import ".."
import "../Kante"
import "../KantePlasma"

Item {
    id: root

    property var controller: null
    property var fields: []
    property int currentIndex: 0
    property var resolution: ({})
    property Item overlayHost: null
    property bool waitingForEditor: false

    signal accepted(var resolution)
    signal dismissed()
    signal editRequested()

    visible: false
    z: 2000
    parent: overlayHost || null
    anchors.fill: parent

    readonly property var currentField: fields.length > 0 && currentIndex < fields.length ? fields[currentIndex] : null
    readonly property int totalFields: fields.length
    readonly property bool hasMore: currentIndex < fields.length - 1

    function openDialog(conflictFields) {
        fields = conflictFields || []
        resolution = {}
        currentIndex = 0
        valuesView.contentY = 0
        waitingForEditor = false
        visible = true
    }

    function closeDialog() {
        visible = false
        waitingForEditor = false
    }

    function advanceToNext() {
        if (currentIndex < fields.length - 1) {
            currentIndex++
            valuesView.contentY = 0
        } else {
            accepted(resolution)
            closeDialog()
        }
    }

    function editorClosed() {
        waitingForEditor = false
        advanceToNext()
    }

    // Dim
    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.45)
        z: -1
        MouseArea { anchors.fill: parent; hoverEnabled: true; onClicked: root.closeDialog() }
    }

    // Card
    Rectangle {
        id: card
        anchors.centerIn: parent
        width: Math.min(parent.width * 0.9, 550)
        height: Math.min(parent.height - 2 * Kirigami.Units.largeSpacing, cardCol.implicitHeight + 40)
        radius: KanteStyle.themed ? 0 : 12
        color: KanteStyle.themed ? "transparent" : Kirigami.Theme.backgroundColor
        border.color: Qt.alpha(Kirigami.Theme.textColor, 0.15)
        border.width: KanteStyle.themed ? 0 : 1
        z: 1

        // Kante: the dialog surface (cut top-right and bottom-left, accent bar), as KanteDialogSkin.
        KanteCard {
            visible: KanteStyle.themed
            anchors.fill: parent
            color: KanteStyle.dialogColor
            barColor: KanteStyle.accentColor
            chamferBottom: KanteStyle.chamfer
        }

        ColumnLayout {
            id: cardCol
            anchors.fill: parent
            anchors.margins: 20
            spacing: 0

            // Header
            RowLayout {
                Layout.fillWidth: true
                Layout.bottomMargin: 8
                Kirigami.Icon {
                    source: "dialog-warning"
                    Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                    Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                    color: KanteStyle.active ? KanteStyle.warningColor : Qt.rgba(1, 0.8, 0, 1)
                }
                KantePlasmaHeading {
                    level: 2
                    text: i18n("Merge conflict")
                    Layout.fillWidth: true
                }
                KantePlasmaToolButton {
                    icon.name: "dialog-close"
                    onClicked: root.closeDialog()
                }
            }

            // Progress
            PC3.Label {
                Layout.fillWidth: true
                Layout.bottomMargin: 4
                text: i18n("Conflict %1 of %2", root.currentIndex + 1, root.totalFields)
                color: Kirigami.Theme.disabledTextColor
                font.pixelSize: Kirigami.Theme.defaultFont.pixelSize * 0.9
            }

            // Progress bar
            KanteProgressBar {
                Layout.fillWidth: true
                Layout.bottomMargin: 16
                visible: KanteStyle.active
                value: (root.currentIndex + 1) / Math.max(1, root.totalFields)
            }
            Rectangle {
                visible: !KanteStyle.active
                Layout.fillWidth: true
                Layout.preferredHeight: 4
                Layout.bottomMargin: 16
                radius: 2
                color: Qt.alpha(Kirigami.Theme.textColor, 0.1)
                Rectangle {
                    width: parent.width * ((root.currentIndex + 1) / Math.max(1, root.totalFields))
                    height: parent.height
                    radius: 2
                    color: Kirigami.Theme.highlightColor
                }
            }

            // Waiting overlay
            PC3.Label {
                Layout.fillWidth: true
                Layout.bottomMargin: 16
                visible: root.waitingForEditor
                text: i18n("Editor is open. Close it to continue.")
                color: Kirigami.Theme.disabledTextColor
                font.italic: true
                horizontalAlignment: Text.AlignHCenter
            }

            // Content (only when not waiting)
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0
                visible: !root.waitingForEditor && root.currentField

                // The values scroll when the window is low; the choices below stay in view.
                Flickable {
                    id: valuesView
                    objectName: "valuesView"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredHeight: values.implicitHeight
                    contentWidth: width
                    contentHeight: values.implicitHeight
                    boundsBehavior: Flickable.StopAtBounds
                    clip: true
                    PC3.ScrollBar.vertical: PC3.ScrollBar {}

                    ColumnLayout {
                        id: values
                        width: valuesView.width
                        spacing: 0

                        // Original state
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: origCol.implicitHeight + 20
                            radius: KanteStyle.themed ? 0 : 8
                            color: KanteStyle.themed ? KanteStyle.sunkenColor : Qt.alpha(Kirigami.Theme.textColor, 0.06)
                            border.color: KanteStyle.themed ? KanteStyle.frameColor : Qt.alpha(Kirigami.Theme.textColor, 0.12)
                            border.width: 1

                            ColumnLayout {
                                id: origCol
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 4
                                PC3.Label {
                                    text: root.currentField ? root.currentField.label : ""
                                    font.bold: true
                                    color: Kirigami.Theme.disabledTextColor
                                }
                                Loader {
                                    Layout.fillWidth: true
                                    active: root.currentField !== null
                                    sourceComponent: root.currentField ? valueDisplayComponent : null
                                    property var field: root.currentField
                                    property string mode: "original"
                                }
                            }
                        }

                        // Arrows
                        Item {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 36

                            Canvas {
                                anchors.fill: parent
                                onPaint: {
                                    var ctx = getContext("2d")
                                    ctx.reset()
                                    var cx = width / 2
                                    var topY = 2
                                    var botY = height - 2
                                    var leftX = width * 0.28
                                    var rightX = width * 0.72
                                    ctx.strokeStyle = Qt.alpha(Kirigami.Theme.textColor, 0.3)
                                    ctx.lineWidth = 2
                                    ctx.setLineDash([4, 3])
                                    ctx.beginPath(); ctx.moveTo(cx, topY); ctx.lineTo(leftX, botY); ctx.stroke()
                                    ctx.beginPath(); ctx.moveTo(cx, topY); ctx.lineTo(rightX, botY); ctx.stroke()
                                    ctx.setLineDash([])
                                    ctx.fillStyle = Qt.alpha(Kirigami.Theme.textColor, 0.3)
                                    ctx.beginPath(); ctx.moveTo(leftX, botY); ctx.lineTo(leftX + 6, botY - 8); ctx.lineTo(leftX - 6, botY - 8); ctx.closePath(); ctx.fill()
                                    ctx.beginPath(); ctx.moveTo(rightX, botY); ctx.lineTo(rightX + 6, botY - 8); ctx.lineTo(rightX - 6, botY - 8); ctx.closePath(); ctx.fill()
                                }
                            }
                        }

                        // Two branches
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12

                            // Kurrent (left)
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: Math.max(60, leftCol.implicitHeight + 20)
                                radius: KanteStyle.themed ? 0 : 8
                                color: root.resolution[(root.currentField || {}).key || ""] === "user"
                                       ? (KanteStyle.themed ? KanteStyle.selectionColor : Qt.alpha(Kirigami.Theme.highlightColor, 0.12))
                                       : "transparent"
                                border.color: root.resolution[(root.currentField || {}).key || ""] === "user"
                                              ? Kirigami.Theme.highlightColor
                                              : (KanteStyle.themed ? KanteStyle.frameColor : Qt.alpha(Kirigami.Theme.textColor, 0.15))
                                border.width: 1

                                ColumnLayout {
                                    id: leftCol
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    spacing: 4
                                    PC3.Label {
                                        text: "Kurrent"
                                        font.bold: true
                                        font.pixelSize: Kirigami.Theme.defaultFont.pixelSize * 0.85
                                        color: KanteStyle.themed ? KanteStyle.accentTextColor : Kirigami.Theme.highlightColor
                                    }
                                    Loader {
                                        Layout.fillWidth: true
                                        active: root.currentField !== null
                                        sourceComponent: root.currentField ? valueDisplayComponent : null
                                        property var field: root.currentField
                                        property string mode: "user"
                                    }
                                }
                            }

                            // Akonadi (right)
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: Math.max(60, rightCol.implicitHeight + 20)
                                radius: KanteStyle.themed ? 0 : 8
                                color: root.resolution[(root.currentField || {}).key || ""] === "server"
                                       ? (KanteStyle.themed ? KanteStyle.selectionColor : Qt.alpha(Kirigami.Theme.highlightColor, 0.12))
                                       : "transparent"
                                border.color: root.resolution[(root.currentField || {}).key || ""] === "server"
                                              ? Kirigami.Theme.highlightColor
                                              : (KanteStyle.themed ? KanteStyle.frameColor : Qt.alpha(Kirigami.Theme.textColor, 0.15))
                                border.width: 1

                                ColumnLayout {
                                    id: rightCol
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    spacing: 4
                                    PC3.Label {
                                        text: "Akonadi"
                                        font.bold: true
                                        font.pixelSize: Kirigami.Theme.defaultFont.pixelSize * 0.85
                                        color: KanteStyle.active ? KanteStyle.infoColor : Qt.rgba(0.6, 0.8, 1, 1)
                                    }
                                    Loader {
                                        Layout.fillWidth: true
                                        active: root.currentField !== null
                                        sourceComponent: root.currentField ? valueDisplayComponent : null
                                        property var field: root.currentField
                                        property string mode: "server"
                                    }
                                }
                            }
                        }
                    }
                }

                // Buttons
                PC3.Label {
                    Layout.fillWidth: true
                    Layout.topMargin: 16
                    text: i18n("Which version do you want to keep?")
                    color: Kirigami.Theme.disabledTextColor
                    font.italic: true
                    horizontalAlignment: Text.AlignHCenter
                }

                // Below each other when a text would be cut: this choice decides what is kept.
                GridLayout {
                    id: choices
                    readonly property real widest: Math.max(mineButton.implicitWidth, serverButton.implicitWidth,
                                                            newButton.implicitWidth)
                    Layout.fillWidth: true
                    Layout.topMargin: 8
                    columnSpacing: 8
                    rowSpacing: 8
                    uniformCellWidths: true
                    columns: width >= 3 * widest + 2 * columnSpacing ? 3 : 1
                    KantePlasmaButton {
                        id: mineButton
                        text: i18n("Mine")
                        emphasis: root.resolution[(root.currentField || {}).key || ""] === "user"
                                  ? KantePlasmaButton.Emphasis.Primary : KantePlasmaButton.Emphasis.Normal
                        icon.name: "edit-undo"
                        highlighted: root.currentField && root.resolution[(root.currentField || {}).key || ""] === "user"
                        onClicked: {
                            var r = root.resolution
                            r[root.currentField.key] = "user"
                            root.resolution = r
                            root.advanceToNext()
                        }
                        Layout.fillWidth: true
                    }
                    KantePlasmaButton {
                        id: serverButton
                        text: "Akonadi"
                        emphasis: root.resolution[(root.currentField || {}).key || ""] === "server"
                                  ? KantePlasmaButton.Emphasis.Primary : KantePlasmaButton.Emphasis.Normal
                        icon.name: "view-refresh"
                        highlighted: root.currentField && root.resolution[(root.currentField || {}).key || ""] === "server"
                        onClicked: {
                            var r = root.resolution
                            r[root.currentField.key] = "server"
                            root.resolution = r
                            root.advanceToNext()
                        }
                        Layout.fillWidth: true
                    }
                    KantePlasmaButton {
                        id: newButton
                        text: i18n("New")
                        emphasis: root.resolution[(root.currentField || {}).key || ""] === "edit"
                                  ? KantePlasmaButton.Emphasis.Primary : KantePlasmaButton.Emphasis.Normal
                        icon.name: "document-edit"
                        highlighted: root.currentField && root.resolution[(root.currentField || {}).key || ""] === "edit"
                        onClicked: {
                            // Accept server value for current field, then open editor for manual changes
                            var r = root.resolution
                            r[root.currentField.key] = "edit"
                            root.resolution = r
                            root.waitingForEditor = true
                            root.editRequested()
                        }
                        Layout.fillWidth: true
                    }
                }
            }
        }
    }

    // Value display component with chip rendering
    Component {
        id: valueDisplayComponent
        Loader {
            Layout.fillWidth: true
            property var fld: field
            property string valMode: mode
            sourceComponent: {
                if (!fld) return null
                if (fld.key === "categories") return chipDisplay
                if (fld.key === "priority") return priorityDisplay
                return textDisplay
            }

            Component {
                id: textDisplay
                PC3.Label {
                    text: {
                        if (!fld) return ""
                        var val = valMode === "user" ? fld.userValue
                                : valMode === "server" ? fld.serverValue
                                : fld.baseValue
                        if (val === undefined || val === null || val === "") return i18n("(empty)")
                        // Dates in the locale's order; toString() would write them in English.
                        if (val instanceof Date) return DateTime.formatDate(val) + " " + DateTime.formatTime(val)
                        return val.toString()
                    }
                    wrapMode: Text.Wrap
                }
            }

            Component {
                id: chipDisplay
                Flow {
                    spacing: 4
                    Repeater {
                        model: {
                            if (!fld) return []
                            var val = valMode === "user" ? fld.userValue
                                    : valMode === "server" ? fld.serverValue
                                    : fld.baseValue
                            if (!val || val === "") return []
                            return val.toString().split(",")
                        }
                        Rectangle {
                            width: chipLabel.implicitWidth + 12
                            height: chipLabel.implicitHeight + 6
                            radius: height / 2
                            color: Qt.alpha(Design.colorForKey(modelData, "label"), 0.15)
                            border.color: Design.colorForKey(modelData, "label")
                            border.width: 1
                            PC3.Label {
                                id: chipLabel
                                anchors.centerIn: parent
                                text: modelData
                                font.pixelSize: Kirigami.Theme.defaultFont.pixelSize * 0.85
                                color: Design.colorForKey(modelData, "label")
                            }
                        }
                    }
                }
            }

            Component {
                id: priorityDisplay
                RowLayout {
                    spacing: 4
                    Kirigami.Icon {
                        source: "flag"
                        Layout.preferredWidth: Kirigami.Units.iconSizes.small
                        Layout.preferredHeight: Kirigami.Units.iconSizes.small
                        property var fldRef: fld
                        property string priMode: valMode
                        color: Design.priorityColor(priMode === "user" ? fldRef.userValue : priMode === "server" ? fldRef.serverValue : fldRef.baseValue)
                    }
                    PC3.Label {
                        text: {
                            if (!fld) return ""
                            var val = valMode === "user" ? fld.userValue
                                    : valMode === "server" ? fld.serverValue
                                    : fld.baseValue
                            var p = parseInt(val)
                            if (p === 1) return i18n("1 (Highest)")
                            if (p === 5) return i18n("5 (Normal)")
                            if (p === 9) return i18n("9 (Lowest)")
                            return "" + p
                        }
                    }
                }
            }
        }
    }
}
