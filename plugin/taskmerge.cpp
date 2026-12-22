#include "taskmerge.h"

#include "taskcalendar.h"

#include <KLocalizedString>

#include <algorithm>
#include <functional>

namespace
{
using Todo = KCalendarCore::Todo;
using Alarm = KCalendarCore::Alarm;
using Recurrence = KCalendarCore::Recurrence;

// Where TaskCalendar::moveOccurrence notes the day an occurrence was moved away from.
const QByteArray kKurrentApp("KURRENT");
const QByteArray kOriginKey("OCCURRENCE-ORIGIN");

struct Field {
    QString key;
    QString label;
    std::function<bool(const Todo::Ptr &, const Todo::Ptr &)> same;
    std::function<QVariant(const Todo::Ptr &)> value; // as the dialog shows it
    std::function<void(const Todo::Ptr &to, const Todo::Ptr &from)> take;
};

// A field whose shown value is all there is to compare.
Field simpleField(const QString &key, const QString &label, const std::function<QVariant(const Todo::Ptr &)> &value,
                  const std::function<void(const Todo::Ptr &, const Todo::Ptr &)> &take)
{
    return {key, label, [value](const auto &a, const auto &b) { return value(a) == value(b); }, value, take};
}

QVariant dateOrNull(const QDateTime &value)
{
    return value.isValid() ? QVariant(value) : QVariant();
}

// "Completed" belongs to the progress; here it counts as no status.
int openStatus(const Todo::Ptr &todo)
{
    return todo->status() == KCalendarCore::Incidence::StatusCompleted ? int(KCalendarCore::Incidence::StatusNone)
                                                                       : int(todo->status());
}

bool sameProgress(const Todo::Ptr &a, const Todo::Ptr &b)
{
    return a->isCompleted() == b->isCompleted() && a->percentComplete() == b->percentComplete();
}

void takeProgress(const Todo::Ptr &to, const Todo::Ptr &from)
{
    const auto status = to->isCompleted() == from->isCompleted() ? to->status() : from->status();
    to->setCompleted(false);
    if (from->hasCompletedDate()) {
        to->setCompleted(from->completed());
    }
    to->setPercentComplete(from->percentComplete());
    to->setStatus(status);
}

void takeDue(const Todo::Ptr &to, const Todo::Ptr &from)
{
    to->setAllDay(from->allDay());
    to->setDtDue(from->dtDue(true), true);
}

// A series on the day it was moved to, away from its rule.
bool occurrenceMoved(const Todo::Ptr &todo)
{
    return todo->recurs() && (todo->dtStart() != todo->dtStart(true) || todo->dtDue() != todo->dtDue(true));
}

bool sameSeries(const Todo::Ptr &a, const Todo::Ptr &b)
{
    if (a->recurs() != b->recurs() || (a->recurs() && *a->recurrence() != *b->recurrence())) {
        return false;
    }
    return a->allDay() == b->allDay() && a->dtStart(true) == b->dtStart(true) && a->dtDue(true) == b->dtDue(true)
           && a->dtStart() == b->dtStart() && a->dtDue() == b->dtDue() && sameProgress(a, b);
}

void copyRules(Recurrence *to, const Recurrence *from)
{
    const auto rules = from->rRules();
    for (const KCalendarCore::RecurrenceRule *rule : rules) {
        to->addRRule(new KCalendarCore::RecurrenceRule(*rule));
    }
    const auto exceptions = from->exRules();
    for (const KCalendarCore::RecurrenceRule *rule : exceptions) {
        to->addExRule(new KCalendarCore::RecurrenceRule(*rule));
    }
    to->setRDates(from->rDates());
    to->setExDates(from->exDates());
    to->setExDateTimes(from->exDateTimes());

    const QList<QDateTime> times = from->rDateTimes();
    for (const QDateTime &time : times) {
        const KCalendarCore::Period period = from->rDateTimePeriod(time);
        if (period.isValid()) {
            to->addRDateTimePeriod(period);
        } else {
            to->addRDateTime(time);
        }
    }
}

// The rule goes last: with one, KCalendarCore reads and writes the dates of the current occurrence.
void takeSeries(const Todo::Ptr &to, const Todo::Ptr &from)
{
    TaskCalendar::forgetOccurrenceMove(to);
    to->clearRecurrence();
    takeProgress(to, from);
    to->setAllDay(from->allDay());
    to->setDtStart(from->dtStart(true));
    to->setDtDue(from->dtDue(true), true);
    if (!from->recurs()) {
        return;
    }

    copyRules(to->recurrence(), from->recurrence());
    if (occurrenceMoved(from)) {
        to->setDtRecurrence(from->dtRecurrence());
        to->setCustomProperty(kKurrentApp, kOriginKey, from->customProperty(kKurrentApp, kOriginKey));
    }
}

// What the dialog writes as "3/4/2030 – 3/5/2030 · Weekly".
QVariant seriesValue(const Todo::Ptr &todo)
{
    return QVariantMap{{QStringLiteral("start"), dateOrNull(todo->hasStartDate() ? todo->dtStart() : QDateTime())},
                       {QStringLiteral("due"), dateOrNull(todo->hasDueDate() ? todo->dtDue() : QDateTime())},
                       {QStringLiteral("preset"), TaskCalendar::recurrencePresetFromTodo(todo)},
                       {QStringLiteral("percent"), todo->isCompleted() ? 100 : todo->percentComplete()}};
}

// Kurrent writes the title into the alarm; another title alone is no other reminder.
bool sameAlarm(const Alarm::Ptr &a, const Alarm::Ptr &b, const QStringList &titles)
{
    Alarm left(*a);
    Alarm right(*b);
    for (Alarm *alarm : {&left, &right}) {
        if (alarm->type() == Alarm::Display && titles.contains(alarm->text())) {
            alarm->setText(QString());
        }
    }
    return left == right;
}

bool hasAlarm(const Todo::Ptr &todo, const Alarm::Ptr &wanted, const QStringList &titles)
{
    const Alarm::List alarms = todo->alarms();
    return std::any_of(alarms.cbegin(), alarms.cend(), [&](const Alarm::Ptr &alarm) {
        return sameAlarm(alarm, wanted, titles);
    });
}

void addAlarmOf(const Todo::Ptr &to, const Todo::Ptr &from, const Alarm::Ptr &alarm)
{
    Alarm::Ptr copy(new Alarm(*alarm));
    copy->setParent(to.data());
    if (copy->type() == Alarm::Display && copy->text() == from->summary()) {
        copy->setText(to->summary());
    }
    to->addAlarm(copy);
}

void takeAlarms(const Todo::Ptr &to, const Todo::Ptr &from)
{
    to->clearAlarms();
    const Alarm::List alarms = from->alarms();
    for (const Alarm::Ptr &alarm : alarms) {
        addAlarmOf(to, from, alarm);
    }
}

// Alarms are a set: what the user removed goes, what the user added comes to the server's.
bool mergeAlarms(const Todo::Ptr &to, const Todo::Ptr &base, const Todo::Ptr &user)
{
    const QStringList titles{base->summary(), user->summary(), to->summary()};
    bool changed = false;
    const Alarm::List before = base->alarms();
    for (const Alarm::Ptr &old : before) {
        if (hasAlarm(user, old, titles)) {
            continue;
        }
        const Alarm::List current = to->alarms();
        for (const Alarm::Ptr &alarm : current) {
            if (sameAlarm(alarm, old, titles)) {
                to->removeAlarm(alarm);
                changed = true;
            }
        }
    }
    const Alarm::List mine = user->alarms();
    for (const Alarm::Ptr &alarm : mine) {
        if (!hasAlarm(base, alarm, titles) && !hasAlarm(to, alarm, titles)) {
            addAlarmOf(to, user, alarm);
            changed = true;
        }
    }
    return changed;
}

// Kurrent's own title in the alarms follows the title.
void takeSummary(const Todo::Ptr &to, const Todo::Ptr &from)
{
    const QString old = to->summary();
    to->setSummary(from->summary(), from->summaryIsRich());
    const Alarm::List alarms = to->alarms();
    for (const Alarm::Ptr &alarm : alarms) {
        if (alarm->type() == Alarm::Display && alarm->text() == old) {
            alarm->setText(to->summary());
        }
    }
}

QList<Field> textFields()
{
    return {
        simpleField(QStringLiteral("summary"), i18n("Summary"), [](const auto &t) { return t->summary(); }, takeSummary),
        simpleField(QStringLiteral("description"), i18n("Description"), [](const auto &t) { return t->description(); },
                    [](const auto &to, const auto &from) { to->setDescription(from->description(), from->descriptionIsRich()); }),
        simpleField(QStringLiteral("priority"), i18n("Priority"), [](const auto &t) { return t->priority(); },
                    [](const auto &to, const auto &from) { to->setPriority(from->priority()); }),
        simpleField(QStringLiteral("categories"), i18n("Labels"),
                    [](const auto &t) { return t->categories().join(QLatin1Char(',')); },
                    [](const auto &to, const auto &from) { to->setCategories(from->categories()); }),
        simpleField(QStringLiteral("location"), i18n("Location"), [](const auto &t) { return t->location(); },
                    [](const auto &to, const auto &from) { to->setLocation(from->location(), from->locationIsRich()); }),
        simpleField(QStringLiteral("secrecy"), i18n("Secrecy"), [](const auto &t) { return int(t->secrecy()); },
                    [](const auto &to, const auto &from) { to->setSecrecy(from->secrecy()); }),
        simpleField(QStringLiteral("parent"), i18n("Parent task"), [](const auto &t) { return t->relatedTo(); },
                    [](const auto &to, const auto &from) { to->setRelatedTo(from->relatedTo()); }),
        simpleField(QStringLiteral("section"), i18n("Section"), [](const auto &t) { return TaskCalendar::sectionFromTodo(t); },
                    [](const auto &to, const auto &from) { TaskCalendar::setSection(to, TaskCalendar::sectionFromTodo(from)); }),
        simpleField(QStringLiteral("column"), i18n("Column"), [](const auto &t) { return TaskCalendar::columnFromTodo(t); },
                    [](const auto &to, const auto &from) { TaskCalendar::setColumn(to, TaskCalendar::columnFromTodo(from)); }),
    };
}

// Of a single task start, due and progress can come from different sides.
QList<Field> dateFields()
{
    return {
        {QStringLiteral("dueDate"), i18n("Due date"),
         [](const auto &a, const auto &b) { return a->dtDue(true) == b->dtDue(true) && a->allDay() == b->allDay(); },
         [](const auto &t) { return dateOrNull(t->dtDue(true)); }, takeDue},
        simpleField(QStringLiteral("startDate"), i18n("Start date"), [](const auto &t) { return dateOrNull(t->dtStart(true)); },
                    [](const auto &to, const auto &from) { to->setDtStart(from->dtStart(true)); }),
        {QStringLiteral("percentComplete"), i18n("Progress"), sameProgress,
         [](const auto &t) { return t->isCompleted() ? 100 : t->percentComplete(); }, takeProgress},
    };
}

// Of a series they belong together: a mix would be an occurrence neither side meant.
Field seriesField()
{
    return {QStringLiteral("recurrence"), i18n("Repeat"), sameSeries, seriesValue, takeSeries};
}

Field statusField()
{
    return {QStringLiteral("status"), i18n("Status"),
            [](const auto &a, const auto &b) { return openStatus(a) == openStatus(b); },
            [](const auto &t) { return openStatus(t); },
            [](const auto &to, const auto &from) {
                if (!to->isCompleted() && !from->isCompleted()) { // else the progress has settled it
                    to->setStatus(from->status());
                }
            }};
}

Field reminderField()
{
    return {QStringLiteral("reminder"), i18n("Reminder"),
            [](const auto &a, const auto &b) {
                return TaskCalendar::reminderMinutesFromTodo(a) == TaskCalendar::reminderMinutesFromTodo(b);
            },
            [](const auto &t) { return TaskCalendar::reminderMinutesFromTodo(t); }, takeAlarms};
}

QList<Field> orderFields()
{
    return {
        simpleField(QStringLiteral("columnOrder"), QString(), [](const auto &t) { return TaskCalendar::columnOrderFromTodo(t); },
                    [](const auto &to, const auto &from) {
                        TaskCalendar::setColumnOrder(to, TaskCalendar::columnOrderFromTodo(from));
                    }),
        simpleField(QStringLiteral("sortOrder"), QString(), [](const auto &t) { return TaskCalendar::appleSortOrderFromTodo(t); },
                    [](const auto &to, const auto &from) {
                        TaskCalendar::setAppleSortOrder(to, TaskCalendar::appleSortOrderFromTodo(from));
                    }),
    };
}

QList<Field> mergeFields(bool series)
{
    QList<Field> fields = textFields();
    fields += series ? QList<Field>{seriesField()} : dateFields();
    fields.append(statusField());
    return fields;
}

QVariantMap clashOf(const Field &field, const Todo::Ptr &base, const Todo::Ptr &user, const Todo::Ptr &server)
{
    return {{QStringLiteral("key"), field.key},
            {QStringLiteral("label"), field.label},
            {QStringLiteral("baseValue"), field.value(base)},
            {QStringLiteral("userValue"), field.value(user)},
            {QStringLiteral("serverValue"), field.value(server)}};
}

bool clashes(const Field &field, const Todo::Ptr &base, const Todo::Ptr &user, const Todo::Ptr &server)
{
    return !field.same(user, base) && !field.same(server, base) && !field.same(user, server);
}
}

namespace TaskMerge
{
Result merge(const Todo::Ptr &base, const Todo::Ptr &user, const Todo::Ptr &server)
{
    Result result;
    result.merged = Todo::Ptr(new Todo(*server));

    // Where one side finished the task, the progress has settled the status too.
    const bool open = !user->isCompleted() && !server->isCompleted();
    const QList<Field> fields = mergeFields(base->recurs() || user->recurs() || server->recurs());
    for (const Field &field : fields) {
        if (field.same(user, base) || field.same(user, server)) {
            continue;
        }
        if (!field.same(server, base)) {
            if (open || field.key != QLatin1String("status")) {
                result.clashes.append(clashOf(field, base, user, server));
            }
            continue;
        }
        field.take(result.merged, user);
        result.keepsMine = true;
    }

    const Field reminder = reminderField();
    if (clashes(reminder, base, user, server)) {
        result.clashes.append(clashOf(reminder, base, user, server));
    } else if (mergeAlarms(result.merged, base, user)) {
        result.keepsMine = true;
    }

    // The place on the board is not worth a question: the last move counts.
    const QList<Field> orders = orderFields();
    for (const Field &field : orders) {
        if (!field.same(user, base) && !field.same(user, server)) {
            field.take(result.merged, user);
            result.keepsMine = true;
        }
    }
    return result;
}

void take(const QString &key, const Todo::Ptr &to, const Todo::Ptr &from)
{
    const QList<Field> fields = QList<Field>{seriesField(), statusField(), reminderField()} + textFields() + dateFields();
    for (const Field &field : fields) {
        if (field.key == key) {
            field.take(to, from);
            return;
        }
    }
}
}
