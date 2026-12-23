// The reminder choice of the task editor and its text in the inspector, in minutes before the
// due time; -1 is "off". Not a .pragma library: i18n() comes from the importing component.

// By position in the editor's combo box.
const CHOICES = [-1, 0, 15, 60, 1440]

function labels(minutes) {
    const plain = [i18n("Off"), i18n("At due time"), i18n("15 minutes before"), i18n("1 hour before"), i18n("1 day before")]
    // A time only another program can set stays a choice for its task.
    return indexFor(minutes) < CHOICES.length ? plain : plain.concat([text(minutes)])
}

function indexFor(minutes) {
    if (minutes === undefined || minutes < 0) {
        return 0
    }
    const index = CHOICES.indexOf(Number(minutes))
    return index < 0 ? CHOICES.length : index
}

function valueFor(index, minutes) {
    return index < CHOICES.length ? CHOICES[Math.max(0, index)] : Number(minutes)
}

function text(m) {
    if (m === undefined || m < 0) {
        return i18n("Off")
    }
    if (m === 0) {
        return i18n("At due time")
    }
    if (m % 1440 === 0) {
        return i18np("%1 day before", "%1 days before", m / 1440)
    }
    if (m % 60 === 0) {
        return i18np("%1 hour before", "%1 hours before", m / 60)
    }
    return i18np("%1 minute before", "%1 minutes before", m)
}
