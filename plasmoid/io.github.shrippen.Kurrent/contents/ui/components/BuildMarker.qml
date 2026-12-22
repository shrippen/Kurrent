import QtQml

// Flags of this build, from the file CMake generates (config/DevBuildMarker.qml.in).
// Loaded by URL: a plain source tree and the KDE Store package have none, so all is off.
QtObject {
    id: build

    property url source: Qt.resolvedUrl("../../config/DevBuildMarker.qml")

    readonly property bool updateCheck: {
        var component = Qt.createComponent(build.source)
        if (component.status !== Component.Ready) {
            return false
        }
        var marker = component.createObject(null)
        var on = !!marker && marker.updateCheck === true
        if (marker) {
            marker.destroy()
        }
        return on
    }
}
