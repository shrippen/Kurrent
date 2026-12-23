import QtQuick
import QtTest
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/components"
import "../../plasmoid/io.github.shrippen.Kurrent/contents/ui/datetime.js" as DateTime

// The merge dialog shows every value readable in the user's language and hands back what was
// chosen for each field.
Item {
    id: scene
    width: 600; height: 500

    readonly property date userDue: new Date(2030, 2, 4, 9, 30)

    MergeConflictDialog {
        id: dialog
        overlayHost: scene
    }

    SignalSpy { id: accepted; target: dialog; signalName: "accepted" }

    SignalSpy { id: editor; target: dialog; signalName: "editRequested" }

    // Texts of all labels and buttons below `item`.
    function textsOf(item) {
        let found = item.text !== undefined ? [String(item.text)] : []
        for (const child of item.children) {
            found = found.concat(textsOf(child))
        }
        return found
    }

    function buttonOf(item, text) {
        if (item.text === text && typeof item.clicked === "function") {
            return item
        }
        for (const child of item.children) {
            const hit = buttonOf(child, text)
            if (hit) {
                return hit
            }
        }
        return null
    }

    TestCase {
        name: "MergeConflict"
        when: windowShown

        function init() {
            accepted.clear()
            editor.clear()
        }

        // What another program changed at the same time reads like in the editor, not as a number.
        function test_valuesReadable_data() {
            const due = new Date(2030, 2, 4, 9, 30)
            const dates = DateTime.formatDate(due) + " " + DateTime.formatTime(due)
            return [
                { tag: "reminder", key: "reminder", value: 15, text: i18np("%1 minute before", "%1 minutes before", 15) },
                { tag: "status", key: "status", value: 6, text: i18n("In process") },
                { tag: "secrecy", key: "secrecy", value: 1, text: i18n("Private") },
                { tag: "series", key: "recurrence", text: dates + " · " + i18n("Weekly"),
                  value: { start: due, due: due, preset: "weekly", percent: 0 } },
                { tag: "no series", key: "recurrence", text: dates + " · " + i18n("None") + " · 50 %",
                  value: { start: undefined, due: due, preset: "none", percent: 50 } }
            ]
        }
        function test_valuesReadable(data) {
            dialog.openDialog([{ key: data.key, label: data.key, baseValue: data.value,
                                 userValue: data.value, serverValue: data.value }])
            tryVerify(() => scene.textsOf(dialog).includes(data.text), 2000,
                      data.text + " in " + scene.textsOf(dialog).join(" | "))
        }

        // "New" opens the editor, which has no field for the column or the parent task.
        function test_newOnlyWhereEditable_data() {
            return [{ tag: "column", key: "column", offered: false }, { tag: "parent", key: "parent", offered: false },
                    { tag: "location", key: "location", offered: true }]
        }
        function test_newOnlyWhereEditable(data) {
            dialog.openDialog([{ key: data.key, label: data.key, baseValue: "a", userValue: "b", serverValue: "c" }])
            tryVerify(() => scene.textsOf(dialog).includes(i18n("Mine")))
            compare(scene.buttonOf(dialog, i18n("New")).visible, data.offered)
        }

        // A date goes through the locale, never through toString() ("Mon Mar 4 …").
        function test_dateFollowsLocale() {
            dialog.openDialog([{ key: "dueDate", label: "Due date", baseValue: undefined,
                                 userValue: scene.userDue, serverValue: new Date(2030, 2, 5, 10, 0) }])
            const expected = DateTime.formatDate(scene.userDue) + " " + DateTime.formatTime(scene.userDue)
            tryVerify(() => scene.textsOf(dialog).includes(expected), 2000, "the due date reads " + expected)
            verify(scene.textsOf(dialog).includes(i18n("(empty)")))
        }

        // The narrowest flyout with long texts (Spanish, French): no choice may be cut.
        function test_choicesFitNarrow() {
            scene.width = 360
            dialog.openDialog([{ key: "summary", label: "Summary", baseValue: "a", userValue: "b", serverValue: "c" }])
            const texts = ["Mine", "Akonadi", "New"].map(text => i18n(text))
            const buttons = texts.map(text => scene.buttonOf(dialog, text))
            buttons[0].text = "Conserver la mienne"
            buttons[2].text = "Escribir de nuevo a mano"
            waitForRendering(scene)
            waitForItemPolished(buttons[0].parent)
            for (const button of buttons) {
                tryVerify(() => button.width >= button.implicitWidth, 1000,
                          button.text + ": " + button.width + " of " + button.implicitWidth)
            }

            // Lowest flyout: every choice stays inside the dialog.
            scene.height = 360
            waitForRendering(scene)
            for (const button of buttons) {
                const bottom = button.mapToItem(scene, 0, button.height).y
                verify(bottom <= scene.height - 20, button.text + " ends at " + bottom + " of " + scene.height)
            }
            scene.height = 500
            scene.width = 600
            buttons.forEach((button, index) => button.text = texts[index])
            tryVerify(() => buttons[0].y === buttons[2].y, 1000, "side by side when there is room")
        }

        // Scrolled down in a long field, the next one starts at its top again.
        function test_nextFieldStartsAtTheTop() {
            scene.height = 360
            const long = "line\n".repeat(60)
            const field = key => ({ key: key, label: key, baseValue: long, userValue: long, serverValue: long })
            dialog.openDialog([field("summary"), field("description")])
            waitForRendering(scene)
            const view = findChild(dialog, "valuesView")
            view.contentY = 120
            scene.buttonOf(dialog, i18n("Mine")).clicked()
            compare(view.contentY, 0)
            scene.height = 500
        }

        function test_choicesGoToTheirField() {
            dialog.openDialog([
                { key: "summary", label: "Summary", baseValue: "a", userValue: "b", serverValue: "c" },
                { key: "priority", label: "Priority", baseValue: 5, userValue: 1, serverValue: 9 }])
            verify(scene.textsOf(dialog).includes(i18n("Conflict %1 of %2", 1, 2)))
            scene.buttonOf(dialog, i18n("Mine")).clicked()
            tryVerify(() => scene.textsOf(dialog).includes(i18n("1 (Highest)")))
            scene.buttonOf(dialog, "Akonadi").clicked()
            compare(accepted.count, 1)
            compare(accepted.signalArguments[0][0].summary, "user")
            compare(accepted.signalArguments[0][0].priority, "server")
            compare(editor.count, 0)
        }

        // The editor comes last, for this task, so it opens with what was chosen before.
        function test_newOpensTheEditorAtTheEnd() {
            dialog.openDialog([
                { key: "summary", label: "Summary", baseValue: "a", userValue: "b", serverValue: "c" },
                { key: "priority", label: "Priority", baseValue: 5, userValue: 1, serverValue: 9 }], 42)
            scene.buttonOf(dialog, i18n("New")).clicked()
            compare(editor.count, 0)
            scene.buttonOf(dialog, i18n("Mine")).clicked()
            compare(accepted.count, 1)
            compare(accepted.signalArguments[0][0].summary, "edit")
            compare(accepted.signalArguments[0][0].priority, "user")
            compare(editor.count, 1)
            compare(editor.signalArguments[0][0], 42)
            verify(!dialog.visible)
        }
    }
}
