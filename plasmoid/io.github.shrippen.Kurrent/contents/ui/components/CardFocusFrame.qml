import QtQuick 2.15
import ".."
import "../Kante"
import "../cardaccess.js" as CardAccess

// Frame around the card the keyboard is on, built only then (hundreds of rows), and scrolls
// the card into view. A click takes the focus too, so E, X, T and Delete act on the clicked
// task, but draws none.
Loader {
    id: frame

    readonly property Item card: parent
    readonly property bool cardFocused: !!card && card.activeFocus
    property bool clicked: false
    readonly property bool shown: cardFocused && !clicked

    /** Call first on every click or tap on the card. */
    function click() {
        clicked = true
        card.forceActiveFocus(Qt.MouseFocusReason)
    }

    onCardFocusedChanged: {
        if (!cardFocused) {
            clicked = false
        }
    }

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
