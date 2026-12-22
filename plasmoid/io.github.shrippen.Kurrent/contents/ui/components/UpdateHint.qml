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
    readonly property bool mayAsk: allowed && configuration.updateCheck
    // `visible` also reads false while an ancestor is hidden; the loader needs this one.
    readonly property bool shown: UpdateChecker.available
    readonly property alias link: releaseLink

    visible: shown
    text: i18n("Version %1 is available.", UpdateChecker.latestVersion)
    dismissible: true
    autoHide: false
    onDismissed: UpdateChecker.dismiss()

    onControllerChanged: {
        UpdateChecker.leave(hint)
        if (controller) {
            UpdateChecker.join(hint)
        }
    }
    Component.onDestruction: UpdateChecker.leave(hint)

    Kirigami.UrlButton {
        id: releaseLink
        text: i18n("Release notes")
        url: UpdateChecker.latestUrl
    }
}
