import QtQuick 2.15
import ".."
import "../Kante"
import "../cardaccess.js" as CardAccess

// Frame around the card the keyboard is on, built only then (hundreds of rows), and scrolls
// the card into view. Controls pass `shown: visualFocus`, so a click draws none.
Loader {
    id: frame

    readonly property Item card: parent
    property bool shown: !!card && card.activeFocus

    anchors.fill: parent
    z: 10
    active: shown
    onLoaded: CardAccess.reveal(card)

    sourceComponent: Rectangle {
        color: "transparent"
        radius: Design.radius
        border.width: KanteStyle.lineWidth
        border.color: KanteStyle.focusColor
    }
}
