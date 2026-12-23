import QtQml

// What the task cards call on the controller.
QtObject {
    function taskSnapshotById(itemId) {
        return { itemId: itemId }
    }
    function writableProjects() {
        return []
    }
    function setTaskCompleted(itemId, completed) {}
    function agendaWouldDetach(itemId, start, end) {
        return false
    }
}
