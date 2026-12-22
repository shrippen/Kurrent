import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.plasma.plasmoid
import ".."
import "../Kante"

// "A newer release exists": link and dismiss. Only loaded in builds nothing else updates
// (UpdateHintLoader).
KanteCallout {
    id: hint

    property var controller: null
    property var configuration: Plasmoid.configuration
    property string version: Plasmoid.metaData.version

    // Demo, smoke test and screenshots never ask.
    readonly property bool allowed: !!controller && !controller.demoMode
            && !controller.smokeTest && !controller.screenshotDir
    // `visible` also reads false while an ancestor is hidden; the loader needs this one.
    readonly property bool shown: UpdateChecker.available
    readonly property alias link: releaseLink

    visible: shown
    text: i18n("Version %1 is available.", UpdateChecker.latestVersion)
    dismissible: true
    autoHide: false
    onDismissed: UpdateChecker.dismiss()

    // Memory first: with the old answer in place the check does not ask again. Bindings,
    // not assignments: the other widget changes these through the shared settings.
    Binding {
        target: UpdateChecker
        property: "memory"
        value: hint.configuration.updateMemory
        restoreMode: Binding.RestoreNone
    }
    Binding {
        target: UpdateChecker
        property: "version"
        value: hint.version
        restoreMode: Binding.RestoreNone
    }
    Binding {
        target: UpdateChecker
        property: "enabled"
        value: hint.allowed && hint.configuration.updateCheck
        restoreMode: Binding.RestoreNone
    }
    // Stored through the controller, never written into the configuration: such a write makes
    // Plasma reload it, and every shared setting not saved in the widget falls back to default.
    Connections {
        target: UpdateChecker
        function onMemoryChanged() {
            if (!hint.controller) {
                return
            }
            hint.controller.storeSetting("updateMemory", UpdateChecker.memory)
        }
    }

    Kirigami.UrlButton {
        id: releaseLink
        text: i18n("Release notes")
        url: UpdateChecker.latestUrl
    }
}
