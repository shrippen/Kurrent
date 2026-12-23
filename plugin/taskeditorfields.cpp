#include "taskcalendar.h"

#include <KCalendarCore/Alarm>
#include <KCalendarCore/Recurrence>

// How the fields of the task editor are written into a task (TaskCalendar::applyEditorFields).
namespace TaskCalendar
{
namespace
{

QDateTime dateTimeFromVariant(const QVariant &value)
{
    if (!value.isValid() || value.isNull()) {
        return {};
    }
    if (value.userType() == QMetaType::QDate) {
        return QDateTime(value.toDate(), QTime(0, 0));
    }
    return value.toDateTime();
}

void applyTextFields(const KCalendarCore::Todo::Ptr &todo, const QVariantMap &fields)
{
    if (fields.contains(QStringLiteral("summary"))) {
        todo->setSummary(fields.value(QStringLiteral("summary")).toString().trimmed());
    }
    if (fields.contains(QStringLiteral("description"))) {
        todo->setDescription(fields.value(QStringLiteral("description")).toString());
    }
    if (fields.contains(QStringLiteral("priority"))) {
        todo->setPriority(fields.value(QStringLiteral("priority")).toInt());
    }
    if (fields.contains(QStringLiteral("categories"))) {
        todo->setCategories(fields.value(QStringLiteral("categories")).toStringList());
    }
    if (fields.contains(QStringLiteral("location"))) {
        todo->setLocation(fields.value(QStringLiteral("location")).toString());
    }
    if (fields.contains(QStringLiteral("allDay"))) {
        todo->setAllDay(fields.value(QStringLiteral("allDay")).toBool());
    }
    if (fields.contains(QStringLiteral("status"))) {
        todo->setStatus(static_cast<KCalendarCore::Incidence::Status>(fields.value(QStringLiteral("status")).toInt()));
    }
    if (fields.contains(QStringLiteral("secrecy"))) {
        todo->setSecrecy(static_cast<KCalendarCore::Incidence::Secrecy>(fields.value(QStringLiteral("secrecy")).toInt()));
    }
}

bool endsSeries(const QVariantMap &fields)
{
    return fields.value(QStringLiteral("recurrencePreset")).toString() == QLatin1String("none");
}

// A series edited here changes the series itself (#29): the shown occurrence's dates
// become DTSTART and DUE, and a moved occurrence goes back to the rule. Both are written
// together (one alone would stretch every occurrence); dates the editor sends back
// unchanged, to the minute, write nothing, so saving a title keeps a move.
void applySeriesDates(const KCalendarCore::Todo::Ptr &todo, const QVariantMap &fields)
{
    const QDateTime shownDue = todo->hasDueDate() ? todo->dtDue() : QDateTime();
    const QDateTime shownStart = todo->hasStartDate() ? todo->dtStart() : QDateTime();
    const bool clearDue = fields.value(QStringLiteral("clearDue")).toBool();
    const bool clearStart = fields.value(QStringLiteral("clearStart")).toBool();
    const QDateTime wantDue = dateTimeFromVariant(fields.value(QStringLiteral("dueDate")));
    const QDateTime wantStart = dateTimeFromVariant(fields.value(QStringLiteral("startDate")));
    const auto moved = [](const QDateTime &want, const QDateTime &shown) {
        return want.isValid() && !(shown.isValid() && qAbs(want.secsTo(shown)) < 60);
    };
    const bool dueChanged = moved(wantDue, shownDue);
    const bool startChanged = moved(wantStart, shownStart);
    if (!dueChanged && !startChanged && !clearDue && !clearStart && !endsSeries(fields)) {
        return;
    }

    const QDateTime newStart = clearStart ? QDateTime() : (startChanged ? wantStart : shownStart);
    const QDateTime newDue = clearDue ? QDateTime() : (dueChanged ? wantDue : shownDue);
    forgetOccurrenceMove(todo);
    todo->setDtStart(newStart);
    todo->setDtDue(newDue, true);
}

void applyPlainDates(const KCalendarCore::Todo::Ptr &todo, const QVariantMap &fields)
{
    const QDateTime wantDue = dateTimeFromVariant(fields.value(QStringLiteral("dueDate")));
    const QDateTime wantStart = dateTimeFromVariant(fields.value(QStringLiteral("startDate")));
    if (fields.value(QStringLiteral("clearDue")).toBool()) {
        todo->setDtDue(QDateTime());
    } else if (wantDue.isValid()) {
        todo->setDtDue(wantDue);
    }
    if (fields.value(QStringLiteral("clearStart")).toBool()) {
        todo->setDtStart(QDateTime());
    } else if (wantStart.isValid()) {
        todo->setDtStart(wantStart);
    }
}

} // namespace

namespace
{
// Alarms the editor leaves as they are still follow the task: the title Kurrent wrote into them,
// and a fixed time (a snooze, "at 11:00"), which a new due date makes meaningless.
void updateKeptAlarms(const KCalendarCore::Todo::Ptr &todo, const QString &oldSummary, const QDateTime &oldDue)
{
    // The editor shows no seconds, so less than a minute is no change.
    constexpr qint64 kMinuteSecs = 60;
    const QDateTime due = dueDateFromTodo(todo);
    const bool moved = due.isValid() != oldDue.isValid() || qAbs(oldDue.secsTo(due)) >= kMinuteSecs;

    const KCalendarCore::Alarm::List alarms = todo->alarms();
    for (const KCalendarCore::Alarm::Ptr &alarm : alarms) {
        if (moved && alarm->hasTime()) {
            todo->removeAlarm(alarm);
            continue;
        }
        if (alarm->type() == KCalendarCore::Alarm::Display && alarm->text() == oldSummary) {
            alarm->setText(todo->summary());
        }
    }
}
}

namespace
{
enum class Before { Open, Completed };

// A series finished in the editor moves on to its next date, as in the list. Progress 100 % says
// "finished" too.
void applyProgress(const KCalendarCore::Todo::Ptr &todo, const QVariantMap &fields, Before before)
{
    constexpr int kDonePercent = 100;
    const QVariant percent = fields.value(QStringLiteral("percentComplete"));
    const QVariant completed = fields.value(QStringLiteral("completed"));
    const bool done = completed.toBool() || percent.toInt() >= kDonePercent;
    if (todo->recurs() && done && before == Before::Open) {
        todo->setStatus(KCalendarCore::Incidence::StatusNone);
        completeTodo(todo, CompleteAction::Mark, QDateTime::currentDateTime());
        return;
    }

    if (completed.isValid() && !(todo->recurs() && done)) { // an ended series stays as it is
        completeTodo(todo, completed.toBool() ? CompleteAction::Mark : CompleteAction::Unmark, QDateTime::currentDateTime());
    }
    if (percent.isValid()) {
        todo->setPercentComplete(percent.toInt());
    }
}
}

void applyEditorFields(const KCalendarCore::Todo::Ptr &todo, const QVariantMap &fields)
{
    const QString oldSummary = todo->summary();
    const QDateTime oldDue = dueDateFromTodo(todo);
    const bool wasCompleted = todo->isCompleted();
    applyTextFields(todo, fields);

    if (todo->recurs()) {
        applySeriesDates(todo, fields);
    } else {
        applyPlainDates(todo, fields);
    }

    if (fields.contains(QStringLiteral("recurrencePreset"))) {
        applyRecurrencePreset(todo, fields.value(QStringLiteral("recurrencePreset")).toString(), QDate::currentDate());
    }
    applyProgress(todo, fields, wasCompleted ? Before::Completed : Before::Open);
    if (fields.contains(QStringLiteral("section"))) {
        setSection(todo, fields.value(QStringLiteral("section")).toString());
    }
    if (fields.contains(QStringLiteral("reminderMinutes"))) {
        const int minutes = fields.value(QStringLiteral("reminderMinutes")).toInt();
        const bool changed = minutes != reminderMinutesFromTodo(todo);
        updateKeptAlarms(todo, oldSummary, oldDue);
        if (changed || reminderMinutesFromTodo(todo) < 0) {
            setReminderMinutes(todo, minutes);
        }
    }
}

} // namespace TaskCalendar
