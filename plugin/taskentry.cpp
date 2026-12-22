#include "taskentry.h"

#include "focusorder.h"
#include "tasklogic.h"

namespace TaskEntries
{

TaskEntry fromShared(const SharedTasks &shared, const SharedTasks::Entry &cached, int indentLevel, bool hasChildren)
{
    const KCalendarCore::Todo::Ptr &todo = cached.todo;
    TaskEntry entry;
    entry.itemId = cached.item.id();
    entry.uid = todo->uid();
    entry.parentUid = todo->relatedTo();
    entry.summary = todo->summary();
    entry.description = todo->description();
    entry.dueDate = TaskCalendar::dueDateFromTodo(todo);
    entry.startDate = TaskCalendar::startDateFromTodo(todo);
    entry.priority = todo->priority();
    entry.completed = todo->isCompleted();
    entry.completedDate = todo->completed();
    entry.recurring = todo->recurs();
    entry.allDay = todo->allDay();
    entry.percentComplete = todo->percentComplete();
    entry.location = todo->location();
    entry.status = static_cast<int>(todo->status());
    entry.secrecy = static_cast<int>(todo->secrecy());
    entry.recurrencePreset = TaskCalendar::recurrencePresetFromTodo(todo);
    entry.joinUrl = TaskLogic::joinUrl(entry.description, entry.location);
    entry.categories = todo->categories();
    entry.collectionId = cached.item.parentCollection().id();
    entry.collectionName = shared.collectionNames().value(entry.collectionId, cached.item.parentCollection().displayName());
    entry.indentLevel = indentLevel;
    entry.hasChildren = hasChildren;
    entry.treeCollapsed = false;
    entry.treeHidden = false;
    entry.reminderMinutes = TaskCalendar::reminderMinutesFromTodo(todo);
    entry.section = TaskCalendar::sectionFromTodo(todo);
    entry.column = TaskCalendar::columnFromTodo(todo);
    entry.attendees = TaskCalendar::attendeesFromTodo(todo);
    entry.kanbanSortOrder = TaskCalendar::kanbanSortOrderFromTodo(todo);
    entry.geoUrl = TaskCalendar::geoMapUrlFromTodo(todo);
    entry.syncing = cached.syncing;
    entry.pendingDelete = cached.pendingDelete;
    return entry;
}

QVariantMap toMap(const TaskEntry &task)
{
    QVariantMap map{{QStringLiteral("progressBand"), TaskLogic::progressBandKey(task.percentComplete)}};
    map.insert(QStringLiteral("itemId"), task.itemId);
    map.insert(QStringLiteral("uid"), task.uid);
    map.insert(QStringLiteral("parentUid"), task.parentUid);
    map.insert(QStringLiteral("summary"), task.summary);
    map.insert(QStringLiteral("description"), task.description);
    map.insert(QStringLiteral("dueDate"), task.dueDate);
    map.insert(QStringLiteral("overdueDays"), TaskLogic::overdueDays(task, QDate::currentDate()));
    map.insert(QStringLiteral("startDate"), task.startDate);
    map.insert(QStringLiteral("completed"), task.completed);
    map.insert(QStringLiteral("categories"), task.categories);
    map.insert(QStringLiteral("collectionId"), task.collectionId);
    map.insert(QStringLiteral("collectionName"), task.collectionName);
    map.insert(QStringLiteral("percentComplete"), task.percentComplete);
    map.insert(QStringLiteral("priority"), task.priority);
    map.insert(QStringLiteral("status"), task.status);
    map.insert(QStringLiteral("secrecy"), task.secrecy);
    map.insert(QStringLiteral("location"), task.location);
    map.insert(QStringLiteral("recurring"), task.recurring);
    map.insert(QStringLiteral("joinUrl"), task.joinUrl);
    map.insert(QStringLiteral("attendees"), task.attendees);
    map.insert(QStringLiteral("geoUrl"), task.geoUrl);
    map.insert(QStringLiteral("syncing"), task.syncing);
    map.insert(QStringLiteral("allDay"), task.allDay);
    map.insert(QStringLiteral("recurrencePreset"), task.recurrencePreset);
    map.insert(QStringLiteral("reminderMinutes"), task.reminderMinutes);
    map.insert(QStringLiteral("hasChildren"), task.hasChildren);
    map.insert(QStringLiteral("indentLevel"), task.indentLevel);
    map.insert(QStringLiteral("section"), task.section);
    return map;
}

QVariantMap toMap(const TaskLogic::QuickAdd &parsed)
{
    QVariantMap out;
    out.insert(QStringLiteral("summary"), parsed.summary);
    out.insert(QStringLiteral("hasDue"), parsed.hasDue);
    out.insert(QStringLiteral("hasDate"), parsed.hasDate);
    out.insert(QStringLiteral("allDay"), parsed.allDay);
    out.insert(QStringLiteral("due"), parsed.due);
    out.insert(QStringLiteral("recurrence"), parsed.recurrence);
    out.insert(QStringLiteral("priority"), parsed.priority);
    out.insert(QStringLiteral("labels"), parsed.labels);
    out.insert(QStringLiteral("collectionId"), parsed.collectionId);
    QVariantList spans;
    for (const TaskLogic::QuickAddSpan &span : parsed.spans) {
        QVariantMap m;
        m.insert(QStringLiteral("start"), span.start);
        m.insert(QStringLiteral("length"), span.length);
        m.insert(QStringLiteral("kind"), span.kind);
        m.insert(QStringLiteral("value"), span.value);
        spans.append(m);
    }
    out.insert(QStringLiteral("spans"), spans);
    return out;
}

QVariantList focusRows(const QList<TaskEntry> &tasks, const QString &search, qint64 collectionId)
{
    const QDate today = QDate::currentDate();
    QVariantList out;
    for (const TaskEntry &task : TaskLogic::focusTasks(tasks, search, collectionId, today)) {
        const TaskLogic::Horizon horizon = TaskLogic::horizonOf(task, today);
        QVariantMap row = toMap(task);
        row.insert(QStringLiteral("horizon"), horizon == TaskLogic::Horizon::Now ? QStringLiteral("now")
                   : horizon == TaskLogic::Horizon::Soon ? QStringLiteral("soon") : QStringLiteral("someday"));
        out.append(row);
    }
    return out;
}

} // namespace TaskEntries
