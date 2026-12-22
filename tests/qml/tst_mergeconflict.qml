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
        }

        // A date goes through the locale, never through toString() ("Mon Mar 4 …").
        function test_dateFollowsLocale() {
            dialog.openDialog([{ key: "dueDate", label: "Due date", baseValue: undefined,
                                 userValue: scene.userDue, serverValue: new Date(2030, 2, 5, 10, 0) }])
            const expected = DateTime.formatDate(scene.userDue) + " " + DateTime.formatTime(scene.userDue)
            tryVerify(() => scene.textsOf(dialog).includes(expected), 2000, "the due date reads " + expected)
            verify(scene.textsOf(dialog).includes(i18n("(empty)")))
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
        }
    }
}
