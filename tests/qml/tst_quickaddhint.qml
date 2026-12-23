import QtQuick
import QtTest
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/components"

// The quick entry spells out the day it read, before Enter saves it.
Item {
    id: scene
    width: 400; height: 200

    QtObject {
        id: fakeController
        property var answer: ({})
        function parseQuickAdd(text, language, projects) { return answer }
        function suggestQuickAdd(text, cursor, language, projects) { return { items: [] } }
    }

    QuickAddField {
        id: field
        width: 300
        controller: fakeController
    }

    TestCase {
        name: "QuickAddHint"
        when: windowShown

        function enter(answer) {
            fakeController.answer = answer
            field.text = ""
            field.text = "Call 12/11"
        }

        function test_namesTheDay() {
            const due = new Date(2026, 11, 11)
            enter({ hasDue: true, hasDate: true, allDay: true, due: due })
            verify(field.whenHint.includes(Qt.locale().toString(due, "ddd")), field.whenHint)
            verify(field.whenHint.includes(Qt.locale().toString(due, Locale.ShortFormat).split(" ")[0]), field.whenHint)
        }

        // In the Agenda a time alone lands on the day of the column, not on the one parsed.
        function test_timeAloneSaysNothing() {
            enter({ hasDue: true, hasDate: false, allDay: false, due: new Date(2026, 11, 11, 18, 0) })
            compare(field.whenHint, "")
        }

        function test_namesTheRepetition() {
            const due = new Date(2026, 11, 28)
            enter({ hasDue: true, hasDate: true, allDay: true, due: due, recurrence: "weekly" })
            verify(field.whenHint.endsWith(" · Repeat: Weekly"), field.whenHint)
            enter({ hasDue: false, hasDate: false, recurrence: "monthly" })
            compare(field.whenHint, "Repeat: Monthly")
        }

        function test_noDate() {
            enter({ hasDue: false, hasDate: false })
            compare(field.whenHint, "")
        }
    }
}
