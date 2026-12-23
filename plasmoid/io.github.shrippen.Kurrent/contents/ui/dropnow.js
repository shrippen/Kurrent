// Drops `item` on what lies under it now. Qt looks for the target only when the item moves; a list
// that scrolled or changed since then would get the drop on the old one.
function drop(item) {
    item.x += 1
    item.x -= 1
    item.Drag.drop()
}
