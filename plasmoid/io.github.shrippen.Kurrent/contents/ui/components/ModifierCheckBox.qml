import QtQuick
import QtQuick.Controls as QQC2

// Check box that knows the keys of the click or key that toggles it ("tick off only with Shift or
// Ctrl"). Qt has no way to ask for them in onToggled.
QQC2.CheckBox {
    id: box

    readonly property bool modifierHeld: (modifiers & (Qt.ShiftModifier | Qt.ControlModifier)) !== 0
    property int modifiers: Qt.NoModifier

    PointHandler {
        onActiveChanged: {
            if (active) {
                box.modifiers = point.modifiers
            }
        }
    }
    Keys.onPressed: function(event) {
        box.modifiers = event.modifiers
        event.accepted = false
    }
}
