import QtQuick

// Loads UpdateHint in builds with KURRENT_UPDATE_CHECK; others load nothing.
Loader {
    id: loader

    required property var controller
    property alias markerSource: marker.source

    active: marker.updateCheck && !!controller
    visible: !!item && item.shown
    source: Qt.resolvedUrl("UpdateHint.qml")
    onLoaded: item.controller = Qt.binding(() => loader.controller)

    BuildMarker {
        id: marker
    }
}
