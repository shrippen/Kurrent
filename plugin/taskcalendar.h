#pragma once

#include <KCalendarCore/Incidence>
#include <KCalendarCore/Todo>

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QVariantMap>
#include <QVector>

namespace TaskCalendar
{

enum class CompleteAction { Unmark, Mark };

QString recurrencePresetFromTodo(const KCalendarCore::Todo::Ptr &todo);
void applyRecurrencePreset(const KCalendarCore::Todo::Ptr &todo, const QString &preset, const QDate &today);
/** A new task as a series: `preset` as above, empty = not one. Without a due date it is due today. */
void startSeries(const KCalendarCore::Todo::Ptr &todo, const QString &preset, const QDate &today);
QString sectionFromTodo(const KCalendarCore::Todo::Ptr &todo);
void setSection(const KCalendarCore::Todo::Ptr &todo, const QString &section);
QString columnFromTodo(const KCalendarCore::Todo::Ptr &todo);
void setColumn(const KCalendarCore::Todo::Ptr &todo, const QString &column);
int columnOrderFromTodo(const KCalendarCore::Todo::Ptr &todo);
void setColumnOrder(const KCalendarCore::Todo::Ptr &todo, int order);
int appleSortOrderFromTodo(const KCalendarCore::Todo::Ptr &todo);
void setAppleSortOrder(const KCalendarCore::Todo::Ptr &todo, int order);
int kanbanSortOrderFromTodo(const KCalendarCore::Todo::Ptr &todo);
void setKanbanSortOrder(const KCalendarCore::Todo::Ptr &todo, int order);
QStringList attendeesFromTodo(const KCalendarCore::Todo::Ptr &todo);
QString geoMapUrlFromTodo(const KCalendarCore::Todo::Ptr &todo);
/**
 * Sets a task's fields from the full editor's values (keys as TaskEditorSheet sends them);
 * a key that is absent leaves the field alone. Used for a new task and for an edit.
 */
void applyEditorFields(const KCalendarCore::Todo::Ptr &todo, const QVariantMap &fields);
bool completeTodo(const KCalendarCore::Todo::Ptr &todo, CompleteAction action, const QDateTime &now);
/**
 * Moves only the current occurrence of a series by `days` (#29): DTRECURRENCE changes,
 * the rule, DTSTART and DUE stay. The occurrence's original day is kept
 * (X-KDE-KURRENT-OCCURRENCE-ORIGIN) so completing continues the series from there.
 * A series without DTSTART moves its DUE occurrence. Returns false for a task without a
 * rule or dates, or for `days == 0`.
 */
bool moveOccurrence(const KCalendarCore::Todo::Ptr &todo, qint64 days);
/** The original day of a moved occurrence, or an invalid date (also once another client
 *  moved the occurrence on). */
QDate occurrenceOrigin(const KCalendarCore::Todo::Ptr &todo);
/** Back to the rule: no DTRECURRENCE, no origin. */
void forgetOccurrenceMove(const KCalendarCore::Todo::Ptr &todo);
/** The series' current occurrence as a task of its own, from start to due, without the rule
 *  (owner, 10.11.2026: a time of its own means detaching, as KOrganizer's "Dissociate"). */
KCalendarCore::Todo::Ptr detachOccurrence(const KCalendarCore::Todo::Ptr &series, const QDateTime &start,
                                          const QDateTime &due);

// -1 = no reminder, 0 = at due, N = N minutes before due.
int reminderMinutesFromTodo(const KCalendarCore::Todo::Ptr &todo);
void setReminderMinutes(const KCalendarCore::Todo::Ptr &todo, int minutes);
QDateTime nextReminderTime(const KCalendarCore::Todo::Ptr &todo, const QDateTime &now);
// A reminder at `when` fires in the scan window (from, now], unless it was the last one sent (`lastSent`).
bool isReminderDue(const QDateTime &when, const QDateTime &from, const QDateTime &now, const QDateTime &lastSent);
void snoozeReminder(const KCalendarCore::Todo::Ptr &todo, const QString &preset, const QDateTime &now);
/// After an edit that moved the due date: a reminder at a fixed time (a snooze) belongs to the old
/// one and goes; without another reminder the task reminds when it is due.
void endSnooze(const KCalendarCore::Todo::Ptr &todo, const QDateTime &oldDue);

/** Due/start for list/editor: empty when unset; local midnight for date-only values. */
QDateTime dueDateFromTodo(const KCalendarCore::Todo::Ptr &todo);
QDateTime startDateFromTodo(const KCalendarCore::Todo::Ptr &todo);

struct BusyInterval {
    QDateTime start;
    QDateTime end;
    QString summary;
    qint64 collectionId = 0;
};

/** Expand opaque (busy) occurrences of an incidence into [start, end) intervals. */
void appendBusyIntervals(const KCalendarCore::Incidence::Ptr &incidence,
                         const QDateTime &rangeStart,
                         const QDateTime &rangeEnd,
                         QVector<BusyInterval> *out);

bool isBusyAt(const QDateTime &when, const QVector<BusyInterval> &intervals);

} // namespace TaskCalendar
