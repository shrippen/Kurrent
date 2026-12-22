pragma Singleton

import QtQuick
import "Kante"

// One update check per process: desktop and panel widgets share it, so they ask once.
// components/UpdateHint.qml sets version, switch and memory from the shared settings.
KanteUpdateCheck {
    project: "kurrent"
    enabled: false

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
