#include "taskcalendar.h"
#include "taskmerge.h"

#include <KCalendarCore/Recurrence>
#include <KCalendarCore/Todo>

#include <QTest>
#include <QUrl>

#include <functional>

using Todo = KCalendarCore::Todo;

namespace
{
const QDateTime kDue(QDate(2030, 3, 4), QTime(9, 0));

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
    void removedAlarmStaysRemoved();
    void reminderClashIsAsked();
};

void TaskMergeTest::everyPairIsKept_data()
{
    QTest::addColumn<bool>("series");
    QTest::newRow("single") << false;
    QTest::newRow("series") << true;
}

// Any edit of Kurrent with any other edit of another program: both are in the result, no question.
void TaskMergeTest::everyPairIsKept()
{
    QFETCH(bool, series);
    const Todo::Ptr base = makeBase(series ? Kind::Series : Kind::Single);
    const QList<Change> own = series ? seriesChanges() : singleChanges();
    const QList<Change> all = plainChanges() + own;
    for (qsizetype mine = 0; mine < all.size(); ++mine) {
        for (qsizetype theirs = 0; theirs < all.size(); ++theirs) {
            const bool bothSeries = series && mine >= plainChanges().size() && theirs >= plainChanges().size();
            if (mine == theirs || bothSeries || all.at(mine).name == "unknown to Kurrent") {
                continue;
            }
            const QByteArray pair = all.at(mine).name + " / " + all.at(theirs).name;
            const TaskMerge::Result result = TaskMerge::merge(base, with(base, {all.at(mine)}), with(base, {all.at(theirs)}));
            Todo::Ptr expected = with(base, {all.at(theirs), all.at(mine)});
            if (all.at(theirs).name == "status") { // finishing an occurrence would clear it
                expected = with(base, {all.at(mine), all.at(theirs)});
            }
            // The alarm carries the title.
            for (const KCalendarCore::Alarm::Ptr &alarm : expected->alarms()) {
                alarm->setText(expected->summary());
            }

            QVERIFY2(result.clashes.isEmpty(), pair + ": " + keysOf(result).join(QLatin1Char(' ')).toUtf8());
            QVERIFY2(result.keepsMine, pair);
            QVERIFY2(*result.merged == *expected, pair);
            QVERIFY2(result.merged->dtDue() == expected->dtDue() && result.merged->dtStart() == expected->dtStart(), pair);
            QVERIFY2(result.merged->customProperties() == expected->customProperties(), pair);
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

    TaskMerge::take(QStringLiteral("recurrence"), result.merged, user);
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

void TaskMergeTest::removedAlarmStaysRemoved()
{
    const Todo::Ptr base = makeBase(Kind::Single);
    TaskCalendar::setReminderMinutes(base, 15);
    const Todo::Ptr user = with(base, {{"off", [](const Todo::Ptr &t) { TaskCalendar::setReminderMinutes(t, -1); }}});
    const Todo::Ptr server = with(base, {{"title", [](const Todo::Ptr &t) { t->setSummary(QStringLiteral("beta")); }}});

    QCOMPARE(TaskMerge::merge(base, user, server).merged->alarms().size(), 0);
}

void TaskMergeTest::reminderClashIsAsked()
{
    const Todo::Ptr base = makeBase(Kind::Single);
    const Todo::Ptr user = with(base, {{"15", [](const Todo::Ptr &t) { TaskCalendar::setReminderMinutes(t, 15); }}});
    const Todo::Ptr server = with(base, {{"60", [](const Todo::Ptr &t) { TaskCalendar::setReminderMinutes(t, 60); }}});

    const TaskMerge::Result result = TaskMerge::merge(base, user, server);
    QCOMPARE(keysOf(result), QStringList{QStringLiteral("reminder")});
    QCOMPARE(TaskCalendar::reminderMinutesFromTodo(result.merged), 60);
    TaskMerge::take(QStringLiteral("reminder"), result.merged, user);
    QCOMPARE(TaskCalendar::reminderMinutesFromTodo(result.merged), 15);
    QCOMPARE(result.merged->alarms().size(), 1);
}

QTEST_MAIN(TaskMergeTest)
#include "taskmerge_test.moc"
