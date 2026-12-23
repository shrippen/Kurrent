#include "taskcalendar.h"
#include "taskmerge.h"

#include <KCalendarCore/ICalFormat>
#include <KCalendarCore/Recurrence>
#include <KCalendarCore/Todo>

#include <QTest>
#include <QUrl>

#include <functional>
#include <tuple>

using Todo = KCalendarCore::Todo;

Q_DECLARE_METATYPE(std::function<void(const KCalendarCore::Alarm::Ptr &)>)

namespace
{
const QDateTime kDue(QDate(2030, 3, 4), QTime(9, 0));
const int kDayMinutes = 24 * 60;

struct Change {
    QByteArray name;
    std::function<void(const Todo::Ptr &)> apply;
};

enum class Kind { Single, Series };

Todo::Ptr makeBase(Kind kind)
{
    Todo::Ptr todo(new Todo);
    todo->setUid(QStringLiteral("merge"));
    todo->setSummary(QStringLiteral("alpha"));
    todo->setDtStart(kDue.addSecs(-3600));
    todo->setDtDue(kDue, true);
    if (kind == Kind::Series) {
        todo->recurrence()->setWeekly(1);
        todo->recurrence()->addExDate(QDate(2030, 3, 18));
    }
    return todo;
}

// Every kind of edit Kurrent makes; each touches fields of its own.
QList<Change> plainChanges()
{
    return {
        {"title", [](const Todo::Ptr &t) { t->setSummary(QStringLiteral("beta")); }},
        {"description", [](const Todo::Ptr &t) { t->setDescription(QStringLiteral("<b>x</b>"), true); }},
        {"priority", [](const Todo::Ptr &t) { t->setPriority(1); }},
        {"labels", [](const Todo::Ptr &t) { t->setCategories({QStringLiteral("a,b"), QStringLiteral("c")}); }},
        {"place", [](const Todo::Ptr &t) { t->setLocation(QStringLiteral("Berlin")); }},
        {"secrecy", [](const Todo::Ptr &t) { t->setSecrecy(KCalendarCore::Incidence::SecrecyPrivate); }},
        {"parent", [](const Todo::Ptr &t) { t->setRelatedTo(QStringLiteral("other")); }},
        {"section", [](const Todo::Ptr &t) { TaskCalendar::setSection(t, QStringLiteral("Home")); }},
        {"column", [](const Todo::Ptr &t) { TaskCalendar::setColumn(t, QStringLiteral("Doing")); }},
        {"column order", [](const Todo::Ptr &t) { TaskCalendar::setColumnOrder(t, 3); }},
        {"sort order", [](const Todo::Ptr &t) { TaskCalendar::setAppleSortOrder(t, 7); }},
        {"reminder", [](const Todo::Ptr &t) { TaskCalendar::setReminderMinutes(t, 15); }},
        {"status", [](const Todo::Ptr &t) { t->setStatus(KCalendarCore::Incidence::StatusInProcess); }},
        {"unknown to Kurrent", [](const Todo::Ptr &t) { t->setUrl(QUrl(QStringLiteral("https://example.org"))); }},
    };
}

QList<Change> singleChanges()
{
    return {
        {"due", [](const Todo::Ptr &t) { t->setDtDue(kDue.addDays(2), true); }},
        {"start", [](const Todo::Ptr &t) { t->setDtStart(kDue.addDays(-2)); }},
        {"progress", [](const Todo::Ptr &t) { t->setPercentComplete(50); }},
    };
}

QList<Change> seriesChanges()
{
    return {
        {"next occurrence", [](const Todo::Ptr &t) {
             TaskCalendar::completeTodo(t, TaskCalendar::CompleteAction::Mark, kDue);
         }},
        {"moved occurrence", [](const Todo::Ptr &t) { TaskCalendar::moveOccurrence(t, 2); }},
        {"no series", [](const Todo::Ptr &t) { t->clearRecurrence(); }},
        {"other rule", [](const Todo::Ptr &t) { t->recurrence()->setMonthly(1); }},
    };
}

// The task as the store reads it back. The format changes details: 86400 s become one day.
Todo::Ptr stored(const Todo::Ptr &todo)
{
    KCalendarCore::ICalFormat format;
    const KCalendarCore::Incidence::Ptr read = format.fromString(format.toICalString(todo));
    return read.dynamicCast<Todo>();
}

QByteArray icsOf(const Todo::Ptr &todo)
{
    Todo::Ptr copy(new Todo(*todo));
    // KCalendarCore adds this line once more with every reading and writing.
    copy->removeNonKDECustomProperty("X-KDE-LIBKCAL-DTRECURRENCE");
    copy->setCreated(kDue);
    copy->setLastModified(kDue);
    QByteArray text;
    const QStringList lines = KCalendarCore::ICalFormat().toICalString(copy).split(QStringLiteral("\r\n"));
    for (const QString &line : lines) {
        if (!line.startsWith(QLatin1String("DTSTAMP"))) {
            text += line.toUtf8() + '\n';
        }
    }
    return text;
}

Todo::Ptr with(const Todo::Ptr &base, const QList<Change> &changes)
{
    Todo::Ptr todo(new Todo(*base));
    for (const Change &change : changes) {
        change.apply(todo);
    }
    return todo;
}

QStringList keysOf(const TaskMerge::Result &result)
{
    QStringList keys;
    for (const QVariant &clash : result.clashes) {
        keys.append(clash.toMap().value(QStringLiteral("key")).toString());
    }
    return keys;
}
}

class TaskMergeTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void everyPairIsKept_data();
    void everyPairIsKept();
    void takingMineIsMine_data();
    void takingMineIsMine();
    void completionAgainstStatus();
    void completedOnBothSides();
    void removedAlarmStaysRemoved_data();
    void removedAlarmStaysRemoved();
    void ownReminderComesFirst();
    void sameReminderIsOne();
    void takenReminderSparesOthers();
    void dueBeforeStartIsAsked();
    void reminderClashIsAsked();
};

void TaskMergeTest::everyPairIsKept_data()
{
    QTest::addColumn<bool>("series");
    QTest::addColumn<bool>("allDay");
    QTest::addColumn<bool>("baseStored"); // or as Kurrent wrote it last
    for (const bool series : {false, true}) {
        for (const bool allDay : {false, true}) {
            for (const bool baseStored : {false, true}) {
                QTest::addRow("%s, %s, base %s", series ? "series" : "single", allDay ? "all day" : "timed",
                              baseStored ? "stored" : "own")
                    << series << allDay << baseStored;
            }
        }
    }
}

// Any edit of Kurrent with any other edit of another program: both are in the result, no question.
void TaskMergeTest::everyPairIsKept()
{
    QFETCH(bool, series);
    QFETCH(bool, allDay);
    QFETCH(bool, baseStored);
    Todo::Ptr base = makeBase(series ? Kind::Series : Kind::Single);
    base->setAllDay(allDay);
    base->newAlarm()->setAudioAlarm(QStringLiteral("bell.ogg"));
    base->alarms().constFirst()->setEndOffset(KCalendarCore::Duration(-86400, KCalendarCore::Duration::Seconds));
    if (series) {
        TaskCalendar::completeTodo(base, TaskCalendar::CompleteAction::Mark, kDue);
    }
    if (baseStored) {
        base = stored(base);
    }
    const QList<Change> own = series ? seriesChanges() : singleChanges();
    const QList<Change> all = plainChanges() + own;
    for (qsizetype mine = 0; mine < all.size(); ++mine) {
        for (qsizetype theirs = 0; theirs < all.size(); ++theirs) {
            const bool bothSeries = series && mine >= plainChanges().size() && theirs >= plainChanges().size();
            if (mine == theirs || bothSeries || all.at(mine).name == "unknown to Kurrent") {
                continue;
            }
            const QByteArray pair = all.at(mine).name + " / " + all.at(theirs).name;
            const TaskMerge::Result result = TaskMerge::merge(base, with(base, {all.at(mine)}), stored(with(base, {all.at(theirs)})));
            Todo::Ptr expected = with(base, {all.at(theirs), all.at(mine)});
            if (all.at(theirs).name == "status") { // finishing an occurrence would clear it
                expected = with(base, {all.at(mine), all.at(theirs)});
            }
            // The alarm carries the title.
            for (const KCalendarCore::Alarm::Ptr &alarm : expected->alarms()) {
                if (alarm->type() == KCalendarCore::Alarm::Display) {
                    alarm->setText(expected->summary());
                }
            }

            QVERIFY2(result.clashes.isEmpty(), pair + ": " + keysOf(result).join(QLatin1Char(' ')).toUtf8());
            QVERIFY2(result.keepsMine, pair);
            const QByteArray got = icsOf(stored(result.merged));
            const QByteArray want = icsOf(stored(expected));
            QVERIFY2(got == want, pair + "\n" + got + "\ninstead of\n" + want);
        }
    }
}

void TaskMergeTest::takingMineIsMine_data()
{
    QTest::addColumn<int>("index");
    const QList<Change> changes = seriesChanges();
    for (qsizetype i = 0; i < changes.size(); ++i) {
        QTest::newRow(changes.at(i).name.constData()) << int(i);
    }
}

// Both changed the series. The server's stands until the user takes the own one, whole.
void TaskMergeTest::takingMineIsMine()
{
    QFETCH(int, index);
    const Todo::Ptr base = makeBase(Kind::Series);
    const Todo::Ptr user = with(base, {seriesChanges().at(index)});
    const Todo::Ptr server = with(base, {{"day", [](const Todo::Ptr &t) {
        t->setDtStart(t->dtStart().addDays(1));
        t->setDtDue(t->dtDue().addDays(1), true);
    }}});

    const TaskMerge::Result result = TaskMerge::merge(base, user, server);
    QCOMPARE(keysOf(result), QStringList{QStringLiteral("recurrence")});
    QVERIFY(!result.keepsMine);
    QVERIFY(*result.merged == *server);

    TaskMerge::take({QStringLiteral("recurrence")}, result.merged, user);
    QVERIFY(*result.merged == *user);
    QCOMPARE(result.merged->dtDue(), user->dtDue());
    QCOMPARE(result.merged->dtStart(), user->dtStart());
    QCOMPARE(TaskCalendar::occurrenceOrigin(result.merged), TaskCalendar::occurrenceOrigin(user));
}

// Finished here, "in process" there: finished.
void TaskMergeTest::completionAgainstStatus()
{
    const Todo::Ptr base = makeBase(Kind::Single);
    const Todo::Ptr done = with(base, {{"done", [](const Todo::Ptr &t) { t->setCompleted(kDue); }}});
    const Todo::Ptr busy = with(base, {{"busy", [](const Todo::Ptr &t) {
        t->setStatus(KCalendarCore::Incidence::StatusInProcess);
    }}});

    for (const auto &[user, server] : {std::pair(done, busy), std::pair(busy, done)}) {
        const TaskMerge::Result result = TaskMerge::merge(base, user, server);
        QVERIFY(result.clashes.isEmpty());
        QVERIFY(result.merged->isCompleted());
        QCOMPARE(result.merged->completed(), kDue);
        QVERIFY(result.merged->status() != KCalendarCore::Incidence::StatusInProcess);
    }
}

void TaskMergeTest::completedOnBothSides()
{
    const Todo::Ptr base = makeBase(Kind::Single);
    const Todo::Ptr user = with(base, {{"done", [](const Todo::Ptr &t) { t->setCompleted(kDue); }}});
    const Todo::Ptr server = with(base, {{"done", [](const Todo::Ptr &t) { t->setCompleted(kDue.addSecs(60)); }}});

    const TaskMerge::Result result = TaskMerge::merge(base, user, server);
    QVERIFY(result.clashes.isEmpty());
    QVERIFY(!result.keepsMine);
    QCOMPARE(result.merged->completed(), kDue.addSecs(60));
}

void TaskMergeTest::removedAlarmStaysRemoved_data()
{
    using KCalendarCore::Alarm;
    using KCalendarCore::Duration;
    using Reshape = std::function<void(const Alarm::Ptr &)>;
    QTest::addColumn<int>("before");
    QTest::addColumn<int>("after");
    QTest::addColumn<Reshape>("reshape");
    const QList<std::pair<QByteArray, Reshape>> shapes{
        {"text", [](const Alarm::Ptr &alarm) { alarm->setText(QStringLiteral("other")); }},
        {"repeated", [](const Alarm::Ptr &alarm) {
             alarm->setSnoozeTime(Duration(300, Duration::Seconds));
             alarm->setRepeatCount(2);
         }},
        {"before the start", [](const Alarm::Ptr &alarm) { alarm->setStartOffset(alarm->endOffset()); }},
        {"sound", [](const Alarm::Ptr &alarm) { alarm->setAudioAlarm(QStringLiteral("bell.ogg")); }},
    };
    for (const auto &[name, reshape] : shapes) {
        QTest::newRow(name + ", off") << 15 << -1 << reshape;
        QTest::newRow(name + ", a day off") << kDayMinutes << -1 << reshape;
        QTest::newRow(name + ", other time") << 15 << 60 << reshape;
    }
}

// Another program stores the reminder in another form, at the same minutes, and changes the title. The
// minutes are changed by the user alone.
void TaskMergeTest::removedAlarmStaysRemoved()
{
    QFETCH(int, before);
    QFETCH(int, after);
    QFETCH(std::function<void(const KCalendarCore::Alarm::Ptr &)>, reshape);
    const Todo::Ptr base = makeBase(Kind::Single);
    TaskCalendar::setReminderMinutes(base, before);
    const Todo::Ptr user = with(base, {{"mine", [after](const Todo::Ptr &t) { TaskCalendar::setReminderMinutes(t, after); }}});
    const Todo::Ptr server = stored(with(base, {{"form", [reshape](const Todo::Ptr &t) {
        reshape(t->alarms().constFirst());
        t->setSummary(QStringLiteral("beta"));
    }}}));

    const TaskMerge::Result result = TaskMerge::merge(base, user, server);
    QVERIFY(result.clashes.isEmpty());
    QVERIFY(result.keepsMine);
    QCOMPARE(TaskCalendar::reminderMinutesFromTodo(result.merged), after);
    QCOMPARE(result.merged->alarms().size(), after < 0 ? 0 : 1);
}

// Another program adds an alarm of its own; Kurrent still shows the reminder set in Kurrent.
void TaskMergeTest::ownReminderComesFirst()
{
    const Todo::Ptr base = makeBase(Kind::Single);
    TaskCalendar::setReminderMinutes(base, 15);
    const Todo::Ptr user = with(base, {{"60", [](const Todo::Ptr &t) { TaskCalendar::setReminderMinutes(t, 60); }}});
    const Todo::Ptr server = with(base, {{"sound", [](const Todo::Ptr &t) {
        const KCalendarCore::Alarm::Ptr sound = t->newAlarm();
        sound->setAudioAlarm(QStringLiteral("bell.ogg"));
        sound->setEndOffset(KCalendarCore::Duration(-300, KCalendarCore::Duration::Seconds));
        sound->setEnabled(true);
    }}});

    const TaskMerge::Result result = TaskMerge::merge(base, user, server);
    QCOMPARE(TaskCalendar::reminderMinutesFromTodo(result.merged), 60);
    QCOMPARE(result.merged->alarms().size(), 2);
}

// The same choice on both sides is one reminder, whatever text and unit it is stored with.
void TaskMergeTest::sameReminderIsOne()
{
    const Todo::Ptr base = makeBase(Kind::Single);
    const Todo::Ptr user = with(base, {{"day", [](const Todo::Ptr &t) { TaskCalendar::setReminderMinutes(t, kDayMinutes); }}});
    const Todo::Ptr server = stored(with(user, {{"text", [](const Todo::Ptr &t) {
        t->alarms().constFirst()->setText(QStringLiteral("Reminder"));
    }}}));

    const TaskMerge::Result result = TaskMerge::merge(base, user, server);
    QVERIFY(result.clashes.isEmpty());
    QCOMPARE(result.merged->alarms().size(), 1);
}

// "Mine" replaces the reminder the dialog showed, not an alarm it did not.
void TaskMergeTest::takenReminderSparesOthers()
{
    const Todo::Ptr base = makeBase(Kind::Single);
    TaskCalendar::setReminderMinutes(base, 15);
    const Todo::Ptr user = with(base, {{"60", [](const Todo::Ptr &t) { TaskCalendar::setReminderMinutes(t, 60); }}});
    const Todo::Ptr server = with(base, {{"30 and a sound", [](const Todo::Ptr &t) {
        TaskCalendar::setReminderMinutes(t, 30);
        const KCalendarCore::Alarm::Ptr sound = t->newAlarm();
        sound->setAudioAlarm(QStringLiteral("bell.ogg"));
        sound->setEndOffset(KCalendarCore::Duration(-300, KCalendarCore::Duration::Seconds));
    }}});

    const TaskMerge::Result result = TaskMerge::merge(base, user, server);
    QCOMPARE(keysOf(result), QStringList{QStringLiteral("reminder")});
    TaskMerge::take({QStringLiteral("reminder")}, result.merged, result.mine);
    QCOMPARE(TaskCalendar::reminderMinutesFromTodo(result.merged), 60);
    QCOMPARE(result.merged->alarms().size(), 2);
}

// Due earlier here, start later there: each fine alone, together the task would end before it starts.
void TaskMergeTest::dueBeforeStartIsAsked()
{
    const Todo::Ptr base = makeBase(Kind::Single);
    base->setDtStart(kDue.addDays(-3));
    const Todo::Ptr dueFirst = with(base, {{"due", [](const Todo::Ptr &t) { t->setDtDue(kDue.addDays(-2), true); }}});
    const Todo::Ptr startLater = with(base, {{"start", [](const Todo::Ptr &t) { t->setDtStart(kDue.addDays(-1)); }}});

    for (const auto &[user, server, key] : {std::tuple(dueFirst, startLater, QStringLiteral("dueDate")),
                                            std::tuple(startLater, dueFirst, QStringLiteral("startDate"))}) {
        const TaskMerge::Result result = TaskMerge::merge(base, user, server);
        QCOMPARE(keysOf(result), QStringList{key});
        QCOMPARE(result.merged->dtDue(), server->dtDue());
        QCOMPARE(result.merged->dtStart(), server->dtStart());

        // "Mine" is the pair of dates the user had.
        TaskMerge::take({key}, result.merged, result.mine);
        QCOMPARE(result.merged->dtDue(), user->dtDue());
        QCOMPARE(result.merged->dtStart(), user->dtStart());
    }
}

void TaskMergeTest::reminderClashIsAsked()
{
    const Todo::Ptr base = makeBase(Kind::Single);
    const Todo::Ptr user = with(base, {{"15", [](const Todo::Ptr &t) { TaskCalendar::setReminderMinutes(t, 15); }}});
    const Todo::Ptr server = with(base, {{"60", [](const Todo::Ptr &t) { TaskCalendar::setReminderMinutes(t, 60); }}});

    const TaskMerge::Result result = TaskMerge::merge(base, user, server);
    QCOMPARE(keysOf(result), QStringList{QStringLiteral("reminder")});
    QCOMPARE(TaskCalendar::reminderMinutesFromTodo(result.merged), 60);
    TaskMerge::take({QStringLiteral("reminder")}, result.merged, user);
    QCOMPARE(TaskCalendar::reminderMinutesFromTodo(result.merged), 15);
    QCOMPARE(result.merged->alarms().size(), 1);
}

QTEST_MAIN(TaskMergeTest)
#include "taskmerge_test.moc"
