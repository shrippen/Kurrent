#include "taskcalendar.h"

#include <KCalendarCore/Alarm>
#include <KCalendarCore/Attendee>
#include <KCalendarCore/Duration>
#include <KCalendarCore/Event>
#include <KCalendarCore/MemoryCalendar>
#include <KCalendarCore/OccurrenceIterator>
#include <KCalendarCore/Recurrence>

#include <QDateTime>
#include <QVariant>
#include <QTime>
#include <QTimeZone>

namespace TaskCalendar
{

namespace
{
using KCalendarCore::RecurrenceRule;

// Is this one of the editor's rules: every day, week, month or year, on the start's day and
// without an end? "Every other week" or "Monday and Thursday" are not.
bool isPlainRule(const KCalendarCore::Todo::Ptr &todo)
{
    constexpr int kEndless = -1;
    const KCalendarCore::Recurrence *recurrence = todo->recurrence();
    const RecurrenceRule::List rules = recurrence->rRules();
    const bool one = rules.size() == 1 && recurrence->exRules().isEmpty() && recurrence->rDates().isEmpty()
        && recurrence->rDateTimes().isEmpty();
    if (!one) {
        return false;
    }

    const RecurrenceRule &rule = *rules.constFirst();
    RecurrenceRule plain;
    plain.setStartDt(rule.startDt());
    plain.setAllDay(rule.allDay());
    plain.setWeekStart(rule.weekStart());
    plain.setRecurrenceType(rule.recurrenceType());
    plain.setFrequency(1);
    plain.setDuration(kEndless);
    if (rule == plain) {
        return true;
    }

    // Others may spell out the start's day: weekly BYDAY=TH, yearly BYMONTH=8;BYMONTHDAY=13.
    const QDate start = recurrence->startDateTime().date();
    switch (rule.recurrenceType()) {
    case RecurrenceRule::rWeekly:
        plain.setByDays({RecurrenceRule::WDayPos(0, start.dayOfWeek())});
        return rule == plain;
    case RecurrenceRule::rMonthly:
        plain.setByMonthDays({start.day()});
        return rule == plain;
    case RecurrenceRule::rYearly:
        plain.setByMonths({start.month()});
        if (rule == plain) {
            return true;
        }
        plain.setByMonthDays({start.day()});
        return rule == plain;
    default:
        return false;
    }
}
}

QString recurrencePresetFromTodo(const KCalendarCore::Todo::Ptr &todo)
{
    if (!todo || !todo->recurs()) {
        return QStringLiteral("none");
    }
    if (!isPlainRule(todo)) {
        return QStringLiteral("other");
    }

    switch (todo->recurrence()->recurrenceType()) {
    case KCalendarCore::Recurrence::rDaily:
        return QStringLiteral("daily");
    case KCalendarCore::Recurrence::rWeekly:
        return QStringLiteral("weekly");
    case KCalendarCore::Recurrence::rMonthlyDay:
    case KCalendarCore::Recurrence::rMonthlyPos:
        return QStringLiteral("monthly");
    case KCalendarCore::Recurrence::rYearlyMonth:
    case KCalendarCore::Recurrence::rYearlyDay:
    case KCalendarCore::Recurrence::rYearlyPos:
        return QStringLiteral("yearly");
    default:
        return QStringLiteral("other");
    }
}

void applyRecurrencePreset(const KCalendarCore::Todo::Ptr &todo, const QString &preset, const QDate &today)
{
    if (!todo) {
        return;
    }
    // Unchanged: a rule of another program and the days left out of a series stay.
    if (preset == QLatin1String("other") || preset == recurrencePresetFromTodo(todo)) {
        return;
    }

    KCalendarCore::Recurrence *recurrence = todo->recurrence();
    recurrence->clear();

    if (preset == QLatin1String("none") || preset.isEmpty()) {
        return;
    }

    if (!todo->hasStartDate()) {
        if (todo->hasDueDate()) {
            todo->setDtStart(todo->dtDue());
        } else {
            todo->setDtStart(QDateTime(today, QTime(0, 0)));
        }
    }

    const QDate anchor = todo->dtStart().date();

    if (preset == QLatin1String("daily")) {
        recurrence->setDaily(1);
    } else if (preset == QLatin1String("weekly")) {
        recurrence->setWeekly(1);
    } else if (preset == QLatin1String("monthly")) {
        recurrence->setMonthly(1);
        recurrence->setMonthlyDate({anchor.day()});
    } else if (preset == QLatin1String("yearly")) {
        recurrence->setYearly(1);
        recurrence->setYearlyDate({anchor.day()});
        recurrence->setYearlyMonth({anchor.month()});
    }
}

void startSeries(const KCalendarCore::Todo::Ptr &todo, const QString &preset, const QDate &today)
{
    if (preset.isEmpty()) {
        return;
    }
    if (!todo->hasDueDate()) {
        todo->setDtDue(QDateTime(today, QTime(0, 0)));
        todo->setAllDay(true);
    }
    applyRecurrencePreset(todo, preset, today);
}

QString sectionFromTodo(const KCalendarCore::Todo::Ptr &todo)
{
    if (!todo) {
        return {};
    }

    const QString kurrentList = todo->customProperty(QByteArray("KURRENT"), QByteArray("LIST"));
    if (!kurrentList.isEmpty()) {
        return kurrentList;
    }

    const QString genericList = todo->customProperty(QByteArray("VCALENDAR"), QByteArray("LIST"));
    if (!genericList.isEmpty()) {
        return genericList;
    }

    return {};
}

void setSection(const KCalendarCore::Todo::Ptr &todo, const QString &section)
{
    if (!todo) {
        return;
    }
    const QString trimmed = section.trimmed();
    if (trimmed.isEmpty()) {
        todo->removeCustomProperty(QByteArray("KURRENT"), QByteArray("LIST"));
        return;
    }
    todo->setCustomProperty(QByteArray("KURRENT"), QByteArray("LIST"), trimmed);
}

QString columnFromTodo(const KCalendarCore::Todo::Ptr &todo)
{
    if (!todo) {
        return {};
    }
    return todo->customProperty(QByteArray("KURRENT"), QByteArray("COLUMN"));
}

void setColumn(const KCalendarCore::Todo::Ptr &todo, const QString &column)
{
    if (!todo) {
        return;
    }
    const QString trimmed = column.trimmed();
    if (trimmed.isEmpty()) {
        todo->removeCustomProperty(QByteArray("KURRENT"), QByteArray("COLUMN"));
        return;
    }
    todo->setCustomProperty(QByteArray("KURRENT"), QByteArray("COLUMN"), trimmed);
}

int columnOrderFromTodo(const KCalendarCore::Todo::Ptr &todo)
{
    if (!todo) {
        return 0;
    }
    bool ok = false;
    const int value = todo->customProperty(QByteArray("KURRENT"), QByteArray("COLUMN-ORDER")).toInt(&ok);
    return ok ? value : 0;
}

void setColumnOrder(const KCalendarCore::Todo::Ptr &todo, int order)
{
    if (!todo) {
        return;
    }
    todo->setCustomProperty(QByteArray("KURRENT"), QByteArray("COLUMN-ORDER"), QString::number(order));
}

int appleSortOrderFromTodo(const KCalendarCore::Todo::Ptr &todo)
{
    if (!todo) {
        return 0;
    }
    bool ok = false;
    const int value = todo->nonKDECustomProperty(QByteArray("X-APPLE-SORT-ORDER")).toInt(&ok);
    return ok ? value : 0;
}

void setAppleSortOrder(const KCalendarCore::Todo::Ptr &todo, int order)
{
    if (!todo) {
        return;
    }
    todo->setNonKDECustomProperty(QByteArray("X-APPLE-SORT-ORDER"), QString::number(order));
}

int kanbanSortOrderFromTodo(const KCalendarCore::Todo::Ptr &todo)
{
    if (!todo) {
        return 0;
    }
    const int apple = appleSortOrderFromTodo(todo);
    if (apple != 0) {
        return apple;
    }
    return columnOrderFromTodo(todo);
}

void setKanbanSortOrder(const KCalendarCore::Todo::Ptr &todo, int order)
{
    if (!todo) {
        return;
    }
    setAppleSortOrder(todo, order);
    setColumnOrder(todo, order);
}

QStringList attendeesFromTodo(const KCalendarCore::Todo::Ptr &todo)
{
    QStringList result;
    if (!todo) {
        return result;
    }
    const KCalendarCore::Attendee::List attendees = todo->attendees();
    for (const KCalendarCore::Attendee &attendee : attendees) {
        const QString label = attendee.name().isEmpty() ? attendee.email() : attendee.name();
        if (!label.isEmpty()) {
            result.append(label);
        }
    }
    return result;
}

QString geoMapUrlFromTodo(const KCalendarCore::Todo::Ptr &todo)
{
    if (!todo || !todo->hasGeo()) {
        return {};
    }
    const float lat = todo->geoLatitude();
    const float lon = todo->geoLongitude();
    if (lat < -90.0f || lat > 90.0f || lon < -180.0f || lon > 180.0f) {
        return {};
    }
    const QString latStr = QString::number(static_cast<double>(lat), 'f', 6);
    const QString lonStr = QString::number(static_cast<double>(lon), 'f', 6);
    return QStringLiteral("https://www.openstreetmap.org/?mlat=%1&mlon=%2#map=16/%1/%2").arg(latStr, lonStr);
}

bool completeTodo(const KCalendarCore::Todo::Ptr &todo, CompleteAction action, const QDateTime &now)
{
    if (!todo) {
        return false;
    }

    if (action == CompleteAction::Unmark) {
        todo->setCompleted(false);
        todo->setPercentComplete(0);
        return true;
    }

    if (!todo->recurs()) {
        // setCompleted(QDateTime) also stores COMPLETED; the heatmap counts completions by it.
        todo->setCompleted(now.isValid() ? now : QDateTime::currentDateTime());
        todo->setPercentComplete(100);
        return true;
    }

    // The current occurrence (DTRECURRENCE-aware); a moved occurrence continues from its
    // original day so the next one is not the day it was moved away from (#29).
    QDateTime anchor = todo->hasDueDate() && todo->dtDue().isValid() ? todo->dtDue() : todo->dtStart();
    if (!anchor.isValid()) {
        anchor = now;
    }
    QDateTime seriesStart = (todo->hasStartDate() && todo->dtStart().isValid()) ? todo->dtStart() : anchor;
    // A moved occurrence continues after the later of its original and its new day: moved
    // earlier, the next one is not the original again; moved later, not one already past.
    const QDate origin = occurrenceOrigin(todo);
    if (origin.isValid() && origin > seriesStart.date()) {
        seriesStart.setDate(origin);
    }
    QDateTime next = todo->recurrence()->getNextDateTime(seriesStart.addSecs(1));
    if (!next.isValid() || next.date() <= seriesStart.date()) {
        const int freq = qMax(1, todo->recurrence()->frequency());
        switch (todo->recurrence()->recurrenceType()) {
        case KCalendarCore::Recurrence::rDaily:
            next = seriesStart.addDays(freq);
            break;
        case KCalendarCore::Recurrence::rWeekly:
            next = seriesStart.addDays(7 * freq);
            break;
        case KCalendarCore::Recurrence::rMonthlyDay:
        case KCalendarCore::Recurrence::rMonthlyPos:
            next = seriesStart.addMonths(freq);
            break;
        case KCalendarCore::Recurrence::rYearlyMonth:
        case KCalendarCore::Recurrence::rYearlyDay:
        case KCalendarCore::Recurrence::rYearlyPos:
            next = seriesStart.addYears(freq);
            break;
        default:
            break;
        }
    }

    if (!next.isValid() || seriesStart.msecsTo(next) <= 0) {
        todo->setCompleted(true);
        todo->setPercentComplete(100);
        return true;
    }
    // DUE keeps its distance to DTSTART (first occurrence). All-day series count in days:
    // a millisecond shift across a DST change put DUE on the wrong day.
    const bool allDay = todo->allDay();
    const QDateTime firstStart = todo->dtStart(true);
    const QDateTime firstDue = todo->dtDue(true);
    QDateTime nextDue = next;
    if (firstDue.isValid() && firstStart.isValid()) {
        nextDue = allDay ? next.addDays(firstStart.date().daysTo(firstDue.date()))
                         : next.addSecs(firstStart.secsTo(firstDue));
    } else if (firstDue.isValid()) {
        nextDue = allDay ? firstDue.addDays(seriesStart.date().daysTo(next.date()))
                         : firstDue.addMSecs(seriesStart.msecsTo(next));
    }
    todo->setDtStart(next);
    todo->setDtDue(nextDue, true);
    // DTSTART now is the current occurrence: drop a DTRECURRENCE left by a move or another
    // client, which would otherwise keep pointing at the completed one.
    forgetOccurrenceMove(todo);
    todo->setCompleted(false);
    todo->setPercentComplete(0);
    return true;
}

namespace
{
const QByteArray kOriginApp("KURRENT");
const QByteArray kOriginKey("OCCURRENCE-ORIGIN");

/** Start of the current occurrence; a series without DTSTART occurs at its DUE. */
QDateTime occurrenceAnchor(const KCalendarCore::Todo::Ptr &todo)
{
    if (todo->hasStartDate() && todo->dtStart().isValid()) {
        return todo->dtStart();
    }
    return todo->hasDueDate() ? todo->dtDue() : QDateTime();
}
} // namespace

QDate occurrenceOrigin(const KCalendarCore::Todo::Ptr &todo)
{
    if (!todo || !todo->recurs()) {
        return {};
    }
    // "origin/moved": only valid while the occurrence still sits on the day Kurrent moved it
    // to. Another client completing or editing the series (KOrganizer advances DTRECURRENCE
    // and keeps unknown properties) makes it stale.
    const QStringList parts = todo->customProperty(kOriginApp, kOriginKey).split(QLatin1Char('/'));
    if (parts.size() != 2) {
        return {};
    }
    const QDate origin = QDate::fromString(parts.at(0), Qt::ISODate);
    const QDate moved = QDate::fromString(parts.at(1), Qt::ISODate);
    const QDateTime anchor = occurrenceAnchor(todo);
    if (!origin.isValid() || !moved.isValid() || !anchor.isValid() || anchor.date() != moved) {
        return {};
    }
    return origin;
}

bool moveOccurrence(const KCalendarCore::Todo::Ptr &todo, qint64 days)
{
    if (!todo || !todo->recurs() || days == 0) {
        return false;
    }
    const QDateTime occurrence = occurrenceAnchor(todo);
    if (!occurrence.isValid()) {
        return false;
    }
    QDate origin = occurrenceOrigin(todo);
    if (!origin.isValid()) {
        origin = occurrence.date();
    }
    const QDateTime moved = occurrence.addDays(days);
    if (moved.date() == origin) {
        todo->removeCustomProperty(kOriginApp, kOriginKey);
    } else {
        todo->setCustomProperty(kOriginApp, kOriginKey,
                                origin.toString(Qt::ISODate) + QLatin1Char('/') + moved.date().toString(Qt::ISODate));
    }
    // Without DTSTART the occurrence is the DUE itself (KCalendarCore returns DTRECURRENCE).
    todo->setDtRecurrence(moved);
    return true;
}

void forgetOccurrenceMove(const KCalendarCore::Todo::Ptr &todo)
{
    if (!todo) {
        return;
    }
    todo->setDtRecurrence(QDateTime());
    todo->removeCustomProperty(kOriginApp, kOriginKey);
}

KCalendarCore::Todo::Ptr detachOccurrence(const KCalendarCore::Todo::Ptr &series, const QDateTime &start,
                                          const QDateTime &due)
{
    if (!series || !start.isValid() || !due.isValid()) {
        return {};
    }
    // What the user sees of the task, copied; the rule, the occurrence and Kurrent's own
    // marks stay with the series. A new UID: other clients see an ordinary task.
    KCalendarCore::Todo::Ptr todo(new KCalendarCore::Todo);
    todo->setSummary(series->summary());
    todo->setDescription(series->description());
    todo->setLocation(series->location());
    todo->setCategories(series->categories());
    todo->setPriority(series->priority());
    todo->setSecrecy(series->secrecy());
    todo->setStatus(series->status());
    todo->setRelatedTo(series->relatedTo());
    setSection(todo, sectionFromTodo(series));
    setColumn(todo, columnFromTodo(series));
    todo->setAllDay(false);
    todo->setDtStart(start);
    todo->setDtDue(due);
    // Every alarm as it is (before the start stays before the start), now the new task's.
    for (const KCalendarCore::Alarm::Ptr &alarm : series->alarms()) {
        KCalendarCore::Alarm::Ptr copy(new KCalendarCore::Alarm(*alarm));
        copy->setParent(todo.data());
        todo->addAlarm(copy);
    }
    return todo;
}

int reminderMinutesFromTodo(const KCalendarCore::Todo::Ptr &todo)
{
    if (!todo) {
        return -1;
    }
    for (const KCalendarCore::Alarm::Ptr &alarm : todo->alarms()) {
        if (!alarm || !alarm->enabled()) {
            continue;
        }
        if (alarm->hasEndOffset()) {
            return qMax(0, -alarm->endOffset().asSeconds() / 60);
        }
        if (alarm->hasStartOffset()) {
            return qMax(0, -alarm->startOffset().asSeconds() / 60);
        }
        if (alarm->time().isValid()) {
            return 0;
        }
    }
    return -1;
}

void setReminderMinutes(const KCalendarCore::Todo::Ptr &todo, int minutes)
{
    if (!todo) {
        return;
    }
    // Unchanged: an alarm of another program keeps its form.
    if (minutes == reminderMinutesFromTodo(todo)) {
        return;
    }
    todo->clearAlarms();
    if (minutes < 0) {
        return;
    }
    KCalendarCore::Alarm::Ptr alarm = todo->newAlarm();
    alarm->setDisplayAlarm(todo->summary());
    alarm->setEnabled(true);
    alarm->setEndOffset(KCalendarCore::Duration(-minutes * 60, KCalendarCore::Duration::Seconds));
}

QDateTime nextReminderTime(const KCalendarCore::Todo::Ptr &todo, const QDateTime &now)
{
    if (!todo || todo->isCompleted() || !now.isValid()) {
        return {};
    }
    QDateTime soonest;
    const QDateTime probe = now.addSecs(-1);
    for (const KCalendarCore::Alarm::Ptr &alarm : todo->alarms()) {
        if (!alarm || !alarm->enabled()) {
            continue;
        }
        const QDateTime next = alarm->nextTime(probe);
        if (!next.isValid()) {
            continue;
        }
        if (!soonest.isValid() || next < soonest) {
            soonest = next;
        }
    }
    return soonest;
}

bool isReminderDue(const QDateTime &when, const QDateTime &from, const QDateTime &now, const QDateTime &lastSent)
{
    if (!when.isValid() || when > now || when <= from) {
        return false;
    }
    return !(lastSent.isValid() && lastSent == when);
}

void snoozeReminder(const KCalendarCore::Todo::Ptr &todo, const QString &preset, const QDateTime &now)
{
    if (!todo || !now.isValid()) {
        return;
    }
    QDateTime when;
    if (preset == QLatin1String("15m")) {
        when = now.addSecs(15 * 60);
    } else if (preset == QLatin1String("1h")) {
        when = now.addSecs(60 * 60);
    } else if (preset == QLatin1String("tomorrow")) {
        when = QDateTime(now.date().addDays(1), QTime(9, 0));
    }
    if (!when.isValid()) {
        return;
    }
    todo->clearAlarms();
    KCalendarCore::Alarm::Ptr alarm = todo->newAlarm();
    alarm->setDisplayAlarm(todo->summary());
    alarm->setEnabled(true);
    alarm->setTime(when);
}

QDateTime dueDateFromTodo(const KCalendarCore::Todo::Ptr &todo)
{
    if (!todo || !todo->hasDueDate()) {
        return {};
    }
    const QDateTime due = todo->dtDue();
    return due.isValid() ? due : QDateTime();
}

QDateTime startDateFromTodo(const KCalendarCore::Todo::Ptr &todo)
{
    if (!todo || !todo->hasStartDate()) {
        return {};
    }
    const QDateTime start = todo->dtStart();
    return start.isValid() ? start : QDateTime();
}

void appendBusyIntervals(const KCalendarCore::Incidence::Ptr &incidence,
                         const QDateTime &rangeStart,
                         const QDateTime &rangeEnd,
                         QVector<BusyInterval> *out)
{
    if (!incidence || !out || !rangeStart.isValid() || !rangeEnd.isValid() || rangeStart >= rangeEnd) {
        return;
    }
    const KCalendarCore::Event::Ptr event = incidence.dynamicCast<KCalendarCore::Event>();
    if (!event) {
        return;
    }
    if (event->transparency() == KCalendarCore::Event::Transparent) {
        return;
    }
    if (incidence->status() == KCalendarCore::Incidence::StatusCanceled) {
        return;
    }

    if (!incidence->recurs()) {
        const QDateTime start = incidence->dtStart();
        const QDateTime end = event->dtEnd();
        if (start.isValid() && end.isValid() && end > rangeStart && start < rangeEnd) {
            out->append({start, end, incidence->summary()});
        }
        return;
    }

    KCalendarCore::MemoryCalendar calendar(QTimeZone::systemTimeZone());
    calendar.addIncidence(incidence);
    KCalendarCore::OccurrenceIterator it(calendar, incidence, rangeStart, rangeEnd);
    while (it.hasNext()) {
        it.next();
        const QDateTime start = it.occurrenceStartDate();
        const QDateTime end = it.occurrenceEndDate();
        if (start.isValid() && end.isValid() && end > rangeStart && start < rangeEnd) {
            out->append({start, end, incidence->summary()});
        }
    }
}

bool isBusyAt(const QDateTime &when, const QVector<BusyInterval> &intervals)
{
    if (!when.isValid()) {
        return false;
    }
    for (const BusyInterval &interval : intervals) {
        if (interval.start.isValid() && interval.end.isValid() && interval.start <= when && when < interval.end) {
            return true;
        }
    }
    return false;
}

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

void applyEditorFields(const KCalendarCore::Todo::Ptr &todo, const QVariantMap &fields)
{
    const QString oldSummary = todo->summary();
    const QDateTime oldDue = dueDateFromTodo(todo);
    applyTextFields(todo, fields);

    if (todo->recurs()) {
        applySeriesDates(todo, fields);
    } else {
        applyPlainDates(todo, fields);
    }

    if (fields.contains(QStringLiteral("completed"))) {
        const bool completed = fields.value(QStringLiteral("completed")).toBool();
        completeTodo(todo, completed ? CompleteAction::Mark : CompleteAction::Unmark, QDateTime::currentDateTime());
        if (!fields.contains(QStringLiteral("percentComplete")) && !todo->recurs()) {
            todo->setPercentComplete(completed ? 100 : 0);
        }
    }
    if (fields.contains(QStringLiteral("percentComplete"))) {
        todo->setPercentComplete(fields.value(QStringLiteral("percentComplete")).toInt());
    }

    if (fields.contains(QStringLiteral("recurrencePreset"))) {
        applyRecurrencePreset(todo, fields.value(QStringLiteral("recurrencePreset")).toString(), QDate::currentDate());
    }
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
