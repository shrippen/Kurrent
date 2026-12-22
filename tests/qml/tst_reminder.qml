import QtQuick
import QtTest
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/reminder.js" as Reminder

// The editor's reminder choice. A time of another program ("30 minutes before") is one more
// choice for that task; without it saving the title removed the reminder.
TestCase {
    name: "ReminderJs"

    function test_roundTrip() {
        for (const minutes of [-1, 0, 15, 60, 1440, 30, 2880]) {
            const index = Reminder.indexFor(minutes)
            compare(Reminder.valueFor(index, minutes), minutes)
            verify(index < Reminder.labels(minutes).length, "a choice for " + minutes)
        }
        compare(Reminder.valueFor(Reminder.indexFor(undefined), undefined), -1)
    }

    function test_ownTimeIsNamed() {
        compare(Reminder.labels(15).length, 5)
        compare(Reminder.labels(undefined).length, 5)
        compare(Reminder.labels(30)[5], Reminder.text(30))
        verify(Reminder.text(30).includes("30"), Reminder.text(30))
        compare(Reminder.text(undefined), i18n("Off"))
    }
}
