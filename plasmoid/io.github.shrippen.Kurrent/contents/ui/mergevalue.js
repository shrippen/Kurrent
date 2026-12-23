// The value of a field in the conflict dialog, as the user reads it. Not a .pragma library: i18n()
// comes from the importing component.
.import "datetime.js" as DateTime
.import "recurrence.js" as Recurrence
.import "reminder.js" as Reminder

// Dates in the locale's order; toString() would write them in English.
function dateText(value) {
    return DateTime.formatDate(value) + " " + DateTime.formatTime(value)
}

// A series: "3/4/2030 9:00 · Weekly", with its progress when it has some.
function seriesText(series) {
    const parts = [series.start, series.due].filter(date => date instanceof Date).map(dateText)
    const dates = parts.filter((part, index) => parts.indexOf(part) === index).join(" – ")
    const rule = Recurrence.labels(series.preset)[Recurrence.indexFor(series.preset)]
    const percent = series.percent > 0 ? series.percent + " %" : ""
    return [dates, rule, percent].filter(part => part).join(" · ")
}

// By KCalendarCore::Incidence::Status.
function statusText(status) {
    switch (status) {
    case 4:
        return i18n("Needs action")
    case 5:
        return i18n("Canceled")
    case 6:
        return i18n("In process")
    default:
        return i18n("None")
    }
}

function text(key, value) {
    switch (key) {
    case "recurrence":
        return seriesText(value)
    case "reminder":
        return Reminder.text(value)
    case "status":
        return statusText(Number(value))
    case "secrecy":
        return [i18n("Public"), i18n("Private"), i18n("Confidential")][Number(value)]
    }
    if (value === undefined || value === null || value === "") {
        return i18n("(empty)")
    }
    return value instanceof Date ? dateText(value) : value.toString()
}
