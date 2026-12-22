pragma Singleton

import QtQuick
import "Kante"

// One update check per process: desktop and panel widgets share it, so they ask once.
// Every components/UpdateHint.qml joins and leaves; without one, or with one that must not
// ask, it stays off.
KanteUpdateCheck {
    project: "kurrent"
    enabled: hints.length > 0 && hints.every(hint => hint.mayAsk)

    property var hints: []

    // Memory first: with the old answer in place the check does not ask again.
    function join(hint) {
        if (hints.length === 0) {
            memory = hint.controller.updateMemory()
            version = hint.version
        }
        hints = hints.concat([hint])
    }

    function leave(hint) {
        hints = hints.filter(other => other !== hint)
    }

    onMemoryChanged: {
        if (hints.length > 0) {
            hints[0].controller.storeUpdateMemory(memory)
        }
    }

    // Kante asks again an hour after a failed try. Without a network that reaches nobody; an
    // error the server sent counts as the day's request.
    property var sent: null
    on_RequestChanged: {
        if (_request) {
            sent = _request
            return
        }
        if (!sent || sent.status === 0 || sent.status === 200) {
            return
        }
        const saved = _read()
        saved.at = Date.now()
        saved.from = version
        _write(saved)
    }
}
