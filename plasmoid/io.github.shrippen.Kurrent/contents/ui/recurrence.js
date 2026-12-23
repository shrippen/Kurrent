// The recurrence choice of the task editor: the position in its combo box and the
// preset name the controller takes. Position 0 is "none". Not a .pragma library: i18n()
// comes from the importing component. Position 5 is a rule from another program that none of
// these can say ("every other week"); it is offered only for such a task and keeps the rule.

function labels(preset) {
    const plain = [i18n("None"), i18n("Daily"), i18n("Weekly"), i18n("Monthly"), i18n("Yearly")]
    return preset === "other" ? plain.concat([i18n("Custom rule")]) : plain
}

function indexFor(preset) {
    switch (String(preset)) {
    case "daily":
        return 1
    case "weekly":
        return 2
    case "monthly":
        return 3
    case "yearly":
        return 4
    case "other":
        return 5
    default:
        return 0
    }
}

function valueFor(index) {
    switch (index) {
    case 1:
        return "daily"
    case 2:
        return "weekly"
    case 3:
        return "monthly"
    case 4:
        return "yearly"
    case 5:
        return "other"
    default:
        return "none"
    }
}
