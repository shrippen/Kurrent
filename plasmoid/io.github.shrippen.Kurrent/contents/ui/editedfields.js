.pragma library

// What an editor writes is only what was changed in it: the rest may be newer by now, or rounded
// for display (a priority band, a time without seconds).

// Status, progress and "done" say one thing together.
var PROGRESS = ["completed", "percentComplete", "status"]

function changed(fields, loaded) {
    function differs(key) {
        return JSON.stringify(fields[key]) !== JSON.stringify(loaded[key])
    }

    var progress = PROGRESS.some(differs)
    var out = {}
    for (var key in fields) {
        if (differs(key) || (progress && PROGRESS.indexOf(key) >= 0)) {
            out[key] = fields[key]
        }
    }
    return out
}
