import QtQuick 2.15
import org.kde.kirigami 2.20 as Kirigami

// Drags a list row through the drag host's proxy (FullView.beginTaskDrag).
DragHandler {
    id: handler

    required property Item row

    target: null
    acceptedButtons: Qt.LeftButton
    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad | PointerDevice.TouchScreen
    enabled: active || !row.awaitingAkonadi // a sync does not end a drag
    // Let a click still expand the row; only a real drag starts DND.
    dragThreshold: Math.round(Kirigami.Units.gridUnit * 0.6)
    grabPermissions: PointerHandler.CanTakeOverFromItems
            | PointerHandler.CanTakeOverFromHandlersOfDifferentType
            | PointerHandler.ApprovesTakeOverByAnything

    function follow() {
        var g = row.mapToGlobal(centroid.position.x, centroid.position.y)
        row.dragHost.updateTaskDragPosition(g.x, g.y)
    }

    onActiveChanged: {
        if (!row.dragHost) {
            return
        }
        if (!active) {
            row.dragHost.endTaskDrag()
            return
        }
        var task = row.task
        row.dragHost.beginTaskDrag({
            "itemId": task.itemId,
            "uid": task.uid,
            "summary": task.summary || "",
            "parentUid": task.parentUid || "",
            "categories": task.categories || [],
            "collectionId": task.collectionId,
            "priority": task.priority
        })
        follow()
    }

    onCentroidChanged: {
        if (active && row.dragHost) {
            follow()
        }
    }
}
