#pragma once

#include "sharedtasks.h"
#include "tasklistmodel.h"
#include "tasklogic.h"

#include <QVariantMap>

/** A task of the shared data as the lists and views know it. */
namespace TaskEntries
{
/// The entry of a shared task; its collection name is looked up in `shared`.
TaskEntry fromShared(const SharedTasks &shared, const SharedTasks::Entry &cached, int indentLevel, bool hasChildren);
/// The map QML reads for `task`.
QVariantMap toMap(const TaskEntry &task);
/// The map QML reads for a read quick entry.
QVariantMap toMap(const TaskLogic::QuickAdd &parsed);
/// The Focus layout's rows (TaskLogic::focusTasks): maps plus "horizon" (now, soon, someday).
QVariantList focusRows(const QList<TaskEntry> &tasks, const QString &search, qint64 collectionId);
} // namespace TaskEntries
