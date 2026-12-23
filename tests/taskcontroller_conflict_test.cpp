#include "memorytaskstore.h"
#include "sharedsettings.h"
#include "taskcalendar.h"
#include "taskcontroller.h"

#include <Akonadi/Collection>

#include <KCalendarCore/Todo>

#include <QJSEngine>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

#include <functional>

namespace
{
const qint64 kTaskId = 1;
const qint64 kCollectionId = 10;
const QString kConflictError = QStringLiteral("Concurrent modification conflict");
const int kUserPriority = 1;
const int kServerPriority = 9;
const int kServerRevision = 5;
}

// The write pipeline's refetch paths (conflict, revision 0, reload) against the memory store.
class TaskControllerConflictTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void cleanup();

    void conflictWithoutFieldClashResubmits();
    void fieldClashAsksTheUser();
    void bothSidesKeepTheirFields();
    void sameChangeOnBothSidesAsksNothing();
    void onlyTheClashIsAsked();
    void queuedEditSurvivesConflict();
    void moveSurvivesConflict();
    void seriesDatesAreOneField();
    void remindersOfBothSidesStay();
    void resolveUserChoiceWritesUserValue();
    void resolveServerChoiceKeepsServerValue();
    void resolveEditChoiceDoesNotSubmit();
    void resolveUserChoiceSetsEachField();
    void resolveEditKeepsTheOtherChoice();
    void refetchFailureSurfacesConflict();
    void queuedEditSurvivesFailedRefetch();
    void editAfterFailedRefetchKeepsBoth();
    void openQuestionSurvivesNextConflict();
    void twoDateQuestionsAnswerApart();
    void dateAnswerFitsAfterSecondConflict_data();
    void dateAnswerFitsAfterSecondConflict();
    void laterAlarmSurvivesAnswer();
    void editorKeepsForeignChange();
    void editorAsksAboutAClash();
    void movedTaskRemindsAfterASnooze_data();
    void movedTaskRemindsAfterASnooze();
    void laterAlarmSurvivesSecondConflict_data();
    void laterAlarmSurvivesSecondConflict();
    void reloadAppliesFreshItem();
    void reloadClearsConflict();
    void revisionZeroRefetchesBeforeSubmit();
    void revisionZeroKeepsForeignChange();
    void revisionZeroRefetchFailureSubmitsAnyway();

private:
    // Detaches the store's copy from the controller's (they share one Todo), so a
    // change of the server side is not a change of the cache.
    void detachServer();
    // The cache learns the store's revision (a fresh test task has none, -1).
    void knowRevision(int revision = kServerRevision);
    void changeServer(int priority, int revision);
    int serverPriority() const;
    KCalendarCore::Todo::Ptr serverTodo() const;
    // `change` arrives from another program while an edit of the user is on its way.
    void changeServer(const std::function<void(const KCalendarCore::Todo::Ptr &)> &change);
    // All fields the full editor writes, as it shows them for `todo`.
    static QVariantMap editorFields(const KCalendarCore::Todo::Ptr &todo);
    void provokeFieldClash(QSignalSpy &merge);
    void waitFinished(QSignalSpy &spy, int count);

    TaskController *m_controller = nullptr;
    MemoryTaskStore *m_store = nullptr;
};

void TaskControllerConflictTest::init()
{
    QStandardPaths::setTestModeEnabled(true);
    qRegisterMetaType<AbstractTaskStore::Result>();
    qRegisterMetaType<QVariantList>();
    m_controller = new TaskController;
    m_controller->resetSharedStateForTest();
    m_store = new MemoryTaskStore;
    m_controller->setTaskStore(m_store);
    m_controller->setAkonadiAvailableForTest(true);

    Akonadi::Collection collection(kCollectionId);
    collection.setName(QStringLiteral("Inbox"));
    collection.setContentMimeTypes({QString::fromLatin1(KCalendarCore::Todo::todoMimeType())});
    collection.setRights(Akonadi::Collection::CanCreateItem | Akonadi::Collection::CanChangeItem
                         | Akonadi::Collection::CanDeleteItem);
    m_controller->installTestCollections({collection});
    m_controller->installTestTask(kTaskId, QStringLiteral("alpha"), kCollectionId);
    detachServer();
}

void TaskControllerConflictTest::cleanup()
{
    m_controller->resetSharedStateForTest();
    delete m_controller;
    m_controller = nullptr;
    m_store = nullptr;
}

void TaskControllerConflictTest::detachServer()
{
    Akonadi::Item item = m_store->item(kTaskId);
    item.setPayload<KCalendarCore::Todo::Ptr>(KCalendarCore::Todo::Ptr(new KCalendarCore::Todo(*item.payload<KCalendarCore::Todo::Ptr>())));
    m_store->seedItem(item);
}

void TaskControllerConflictTest::knowRevision(int revision)
{
    Akonadi::Item item = m_store->item(kTaskId);
    item.setRevision(revision);
    m_store->seedItem(item);
    m_controller->testApplyExternalItem(item);
    detachServer();
}

void TaskControllerConflictTest::changeServer(int priority, int revision)
{
    detachServer();
    Akonadi::Item item = m_store->item(kTaskId);
    item.payload<KCalendarCore::Todo::Ptr>()->setPriority(priority);
    item.setRevision(revision);
    m_store->seedItem(item);
}

int TaskControllerConflictTest::serverPriority() const
{
    return m_store->item(kTaskId).payload<KCalendarCore::Todo::Ptr>()->priority();
}

KCalendarCore::Todo::Ptr TaskControllerConflictTest::serverTodo() const
{
    return m_store->item(kTaskId).payload<KCalendarCore::Todo::Ptr>();
}

void TaskControllerConflictTest::changeServer(const std::function<void(const KCalendarCore::Todo::Ptr &)> &change)
{
    detachServer();
    Akonadi::Item item = m_store->item(kTaskId);
    change(item.payload<KCalendarCore::Todo::Ptr>());
    item.setRevision(kServerRevision + 1);
    m_store->seedItem(item);
}

void TaskControllerConflictTest::waitFinished(QSignalSpy &spy, int count)
{
    QTRY_COMPARE_WITH_TIMEOUT(spy.size(), count, 2000);
}

// The user's edit is rejected, the server changed another field only.
void TaskControllerConflictTest::conflictWithoutFieldClashResubmits()
{
    knowRevision();
    QSignalSpy finished(m_store, &AbstractTaskStore::finished);
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);

    m_store->failNext(kConflictError);
    m_controller->setTaskPriority(kTaskId, kUserPriority);
    waitFinished(finished, 2);

    QCOMPARE(merge.size(), 0);
    QCOMPARE(m_controller->conflictItemId(), -1);
    QCOMPARE(serverPriority(), m_controller->testTaskPriority(kTaskId));
    QVERIFY(serverPriority() != 0);
    QVERIFY(!m_controller->testTaskSyncing(kTaskId));
}

// Kurrent sets the place, another program the title and an own property: all stay.
void TaskControllerConflictTest::bothSidesKeepTheirFields()
{
    knowRevision();
    changeServer([](const KCalendarCore::Todo::Ptr &todo) {
        todo->setSummary(QStringLiteral("beta"));
        todo->setUrl(QUrl(QStringLiteral("https://example.org")));
    });
    QSignalSpy finished(m_store, &AbstractTaskStore::finished);
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);

    m_store->failNext(kConflictError);
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("location"), QStringLiteral("Berlin")},
                                           {QStringLiteral("section"), QStringLiteral("Home")}});
    waitFinished(finished, 2);

    QCOMPARE(merge.size(), 0);
    QCOMPARE(serverTodo()->summary(), QStringLiteral("beta"));
    QCOMPARE(serverTodo()->url(), QUrl(QStringLiteral("https://example.org")));
    QCOMPARE(serverTodo()->location(), QStringLiteral("Berlin"));
    QCOMPARE(TaskCalendar::sectionFromTodo(serverTodo()), QStringLiteral("Home"));
}

void TaskControllerConflictTest::sameChangeOnBothSidesAsksNothing()
{
    knowRevision();
    changeServer([](const KCalendarCore::Todo::Ptr &todo) {
        todo->setLocation(QStringLiteral("Berlin"));
    });
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);

    m_store->failNext(kConflictError);
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("location"), QStringLiteral("Berlin")}});
    QTRY_VERIFY(!m_controller->testTaskSyncing(kTaskId));

    QCOMPARE(merge.size(), 0);
    QCOMPARE(serverTodo()->location(), QStringLiteral("Berlin"));
}

// Both change the title, only Kurrent the place. The place is saved whatever the dialog does.
void TaskControllerConflictTest::onlyTheClashIsAsked()
{
    knowRevision();
    changeServer([](const KCalendarCore::Todo::Ptr &todo) {
        todo->setSummary(QStringLiteral("beta"));
        todo->setPriority(kServerPriority);
    });
    QSignalSpy finished(m_store, &AbstractTaskStore::finished);
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);

    m_store->failNext(kConflictError);
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("summary"), QStringLiteral("gamma")},
                                           {QStringLiteral("location"), QStringLiteral("Berlin")}});
    waitFinished(finished, 2);

    QCOMPARE(merge.size(), 1);
    const QVariantList fields = merge.at(0).at(0).toList();
    QCOMPARE(fields.size(), 1);
    QCOMPARE(fields.at(0).toMap().value(QStringLiteral("key")).toString(), QStringLiteral("summary"));
    QCOMPARE(serverTodo()->location(), QStringLiteral("Berlin"));
    QCOMPARE(serverTodo()->summary(), QStringLiteral("beta"));

    m_controller->resolveMergeConflict({{QStringLiteral("summary"), QStringLiteral("user")}});
    waitFinished(finished, 3);
    QCOMPARE(serverTodo()->summary(), QStringLiteral("gamma"));
    QCOMPARE(serverTodo()->location(), QStringLiteral("Berlin"));
    QCOMPARE(serverPriority(), kServerPriority);
}

// A second edit waits while the first one is on its way and meets the conflict.
void TaskControllerConflictTest::queuedEditSurvivesConflict()
{
    knowRevision();
    changeServer([](const KCalendarCore::Todo::Ptr &todo) {
        todo->setSummary(QStringLiteral("beta"));
    });

    m_store->failNext(kConflictError);
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("location"), QStringLiteral("Berlin")}});
    m_controller->setTaskPriority(kTaskId, kUserPriority);
    const int wanted = m_controller->testTaskPriority(kTaskId);
    QTRY_VERIFY(!m_controller->testTaskSyncing(kTaskId));

    QCOMPARE(serverTodo()->summary(), QStringLiteral("beta"));
    QCOMPARE(serverTodo()->location(), QStringLiteral("Berlin"));
    QCOMPARE(serverPriority(), wanted);
}

void TaskControllerConflictTest::moveSurvivesConflict()
{
    const qint64 kOtherCollection = 11;
    Akonadi::Collection inbox(kCollectionId);
    Akonadi::Collection other(kOtherCollection);
    for (Akonadi::Collection *collection : {&inbox, &other}) {
        collection->setContentMimeTypes({QString::fromLatin1(KCalendarCore::Todo::todoMimeType())});
        collection->setRights(Akonadi::Collection::AllRights);
    }
    m_controller->installTestCollections({inbox, other});
    knowRevision();
    changeServer([](const KCalendarCore::Todo::Ptr &todo) {
        todo->setSummary(QStringLiteral("beta"));
    });

    m_store->failNext(kConflictError);
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("location"), QStringLiteral("Berlin")},
                                           {QStringLiteral("collectionId"), kOtherCollection}});
    QTRY_VERIFY(!m_controller->testTaskSyncing(kTaskId));

    QCOMPARE(m_store->item(kTaskId).parentCollection().id(), kOtherCollection);
    QCOMPARE(serverTodo()->summary(), QStringLiteral("beta"));
}

// Kurrent moves a weekly task on, another program moves the same series: rule and dates belong
// together and are asked as one.
void TaskControllerConflictTest::seriesDatesAreOneField()
{
    const QDateTime due(QDate(2030, 3, 4), QTime(9, 0));
    Akonadi::Item item = m_store->item(kTaskId);
    const KCalendarCore::Todo::Ptr series = item.payload<KCalendarCore::Todo::Ptr>();
    series->setDtStart(due);
    series->setDtDue(due, true);
    series->recurrence()->setWeekly(1);
    m_store->seedItem(item);
    knowRevision();
    changeServer([&](const KCalendarCore::Todo::Ptr &todo) {
        todo->setDtStart(due.addDays(1));
        todo->setDtDue(due.addDays(1), true);
    });
    QSignalSpy finished(m_store, &AbstractTaskStore::finished);
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);

    m_store->failNext(kConflictError);
    m_controller->setTaskCompleted(kTaskId, true);
    QTRY_COMPARE(merge.size(), 1);
    const QVariantList fields = merge.at(0).at(0).toList();
    QCOMPARE(fields.size(), 1);
    QCOMPARE(fields.at(0).toMap().value(QStringLiteral("key")).toString(), QStringLiteral("recurrence"));
    QCOMPARE(serverTodo()->dtDue(), due.addDays(1));

    m_controller->resolveMergeConflict({{QStringLiteral("recurrence"), QStringLiteral("user")}});
    waitFinished(finished, 2);
    QCOMPARE(serverTodo()->dtDue(), due.addDays(7));
    QCOMPARE(serverTodo()->dtStart(), due.addDays(7));
    QVERIFY(serverTodo()->recurs());
    QCOMPARE(serverTodo()->recurrence()->recurrenceType(), ushort(KCalendarCore::Recurrence::rWeekly));
    QVERIFY(!serverTodo()->isCompleted());
}

// Kurrent sets a reminder and a title, another program an alarm that plays a sound.
void TaskControllerConflictTest::remindersOfBothSidesStay()
{
    knowRevision();
    changeServer([](const KCalendarCore::Todo::Ptr &todo) {
        const KCalendarCore::Alarm::Ptr alarm = todo->newAlarm();
        alarm->setAudioAlarm(QStringLiteral("bell.ogg"));
        alarm->setTime(QDateTime(QDate(2030, 3, 4), QTime(9, 0)));
        alarm->setEnabled(false);
    });
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);

    m_store->failNext(kConflictError);
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("summary"), QStringLiteral("gamma")},
                                           {QStringLiteral("dueDate"), QDateTime(QDate(2030, 3, 4), QTime(9, 0))},
                                           {QStringLiteral("reminderMinutes"), 15}});
    QTRY_VERIFY(!m_controller->testTaskSyncing(kTaskId));

    QCOMPARE(merge.size(), 0);
    QCOMPARE(serverTodo()->alarms().size(), 2);
    QCOMPARE(TaskCalendar::reminderMinutesFromTodo(serverTodo()), 15);
}

void TaskControllerConflictTest::provokeFieldClash(QSignalSpy &merge)
{
    knowRevision();
    changeServer(kServerPriority, kServerRevision + 1);
    QSignalSpy finished(m_store, &AbstractTaskStore::finished);

    m_store->failNext(kConflictError);
    m_controller->setTaskPriority(kTaskId, kUserPriority);
    QTRY_COMPARE_WITH_TIMEOUT(merge.size(), 1, 2000);
}

void TaskControllerConflictTest::fieldClashAsksTheUser()
{
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);
    provokeFieldClash(merge);

    const QVariantList fields = merge.at(0).at(0).toList();
    QCOMPARE(merge.at(0).at(1).toLongLong(), kTaskId);
    QCOMPARE(fields.size(), 1);
    const QVariantMap field = fields.at(0).toMap();
    QCOMPARE(field.value(QStringLiteral("key")).toString(), QStringLiteral("priority"));
    QCOMPARE(field.value(QStringLiteral("serverValue")).toInt(), kServerPriority);
    QCOMPARE(m_controller->conflictItemId(), kTaskId);
}

void TaskControllerConflictTest::resolveUserChoiceWritesUserValue()
{
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);
    provokeFieldClash(merge);
    const int userValue = merge.at(0).at(0).toList().at(0).toMap().value(QStringLiteral("userValue")).toInt();
    QSignalSpy finished(m_store, &AbstractTaskStore::finished);

    m_controller->resolveMergeConflict({{QStringLiteral("priority"), QStringLiteral("user")}});
    waitFinished(finished, 1);

    QCOMPARE(serverPriority(), userValue);
    QVERIFY(serverPriority() != kServerPriority);
    QCOMPARE(m_controller->conflictItemId(), -1);
}

void TaskControllerConflictTest::resolveServerChoiceKeepsServerValue()
{
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);
    provokeFieldClash(merge);
    QSignalSpy finished(m_store, &AbstractTaskStore::finished);

    m_controller->resolveMergeConflict({{QStringLiteral("priority"), QStringLiteral("server")}});
    QTest::qWait(100);

    QCOMPARE(finished.size(), 0); // it is there already
    QVERIFY(!m_controller->testTaskSyncing(kTaskId));
    QCOMPARE(serverPriority(), kServerPriority);
    QCOMPARE(m_controller->testTaskPriority(kTaskId), kServerPriority);
    QCOMPARE(m_controller->conflictItemId(), -1);
}

void TaskControllerConflictTest::resolveEditChoiceDoesNotSubmit()
{
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);
    provokeFieldClash(merge);
    QSignalSpy finished(m_store, &AbstractTaskStore::finished);

    m_controller->resolveMergeConflict({{QStringLiteral("priority"), QStringLiteral("edit")}});
    QTest::qWait(100);

    QCOMPARE(finished.size(), 0);
    QCOMPARE(serverPriority(), kServerPriority);
    QCOMPARE(m_controller->conflictItemId(), -1);
    // Nothing is on its way: a task marked as saving ignores every later change from outside.
    QVERIFY(!SharedTasks::instance().tasks().value(kTaskId).syncing);
}

// The debug conflict offers summary and priority; taking the user's side writes both.
void TaskControllerConflictTest::resolveUserChoiceSetsEachField()
{
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);
    m_controller->testMergeConflict();
    QCOMPARE(merge.size(), 1);
    QSignalSpy finished(m_store, &AbstractTaskStore::finished);

    m_controller->resolveMergeConflict({{QStringLiteral("summary"), QStringLiteral("user")},
                                        {QStringLiteral("priority"), QStringLiteral("user")}});
    waitFinished(finished, 1);

    const KCalendarCore::Todo::Ptr stored = m_store->item(kTaskId).payload<KCalendarCore::Todo::Ptr>();
    QCOMPARE(stored->summary(), QStringLiteral("alpha (edited)"));
    QCOMPARE(stored->priority(), kUserPriority);
}

// "Mine" for the title, "New" for the priority: the title is kept whatever the editor does.
void TaskControllerConflictTest::resolveEditKeepsTheOtherChoice()
{
    m_controller->testMergeConflict();
    QSignalSpy finished(m_store, &AbstractTaskStore::finished);

    m_controller->resolveMergeConflict({{QStringLiteral("summary"), QStringLiteral("user")},
                                        {QStringLiteral("priority"), QStringLiteral("edit")}});
    waitFinished(finished, 1);

    const KCalendarCore::Todo::Ptr stored = m_store->item(kTaskId).payload<KCalendarCore::Todo::Ptr>();
    QCOMPARE(stored->summary(), QStringLiteral("alpha (edited)"));
    QCOMPARE(stored->priority(), kServerPriority);
}

void TaskControllerConflictTest::refetchFailureSurfacesConflict()
{
    knowRevision();
    QSignalSpy finished(m_store, &AbstractTaskStore::finished);

    m_store->failNext(kConflictError);
    m_store->failNextFetch();
    m_controller->setTaskPriority(kTaskId, kUserPriority);
    QTRY_COMPARE_WITH_TIMEOUT(m_controller->conflictItemId(), kTaskId, 2000);

    QVERIFY(!m_controller->testTaskSyncing(kTaskId));
    QCOMPARE(m_controller->testInflight(kTaskId), 0);
    QCOMPARE(finished.size(), 1);
}

// The version of the other program cannot be read. An edit made meanwhile is still written, and later
// changes from outside still arrive.
void TaskControllerConflictTest::queuedEditSurvivesFailedRefetch()
{
    knowRevision();
    detachServer();
    m_store->failNext(kConflictError);
    m_store->failNextFetch();
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("location"), QStringLiteral("Berlin")}});
    m_controller->setTaskPriority(kTaskId, kUserPriority);
    const int wanted = m_controller->testTaskPriority(kTaskId);
    QTRY_VERIFY(!m_controller->testTaskSyncing(kTaskId));

    QCOMPARE(serverPriority(), wanted);
    QCOMPARE(serverTodo()->location(), QStringLiteral("Berlin"));
    changeServer(kServerPriority, kServerRevision + 5);
    m_controller->testApplyExternalItem(m_store->item(kTaskId));
    QCOMPARE(m_controller->testTaskPriority(kTaskId), kServerPriority);
}

// Nothing was written; the next edit meets the same conflict and must know what was there before both.
void TaskControllerConflictTest::editAfterFailedRefetchKeepsBoth()
{
    knowRevision();
    changeServer([](const KCalendarCore::Todo::Ptr &todo) {
        todo->setSummary(QStringLiteral("beta"));
    });
    m_store->failNext(kConflictError);
    m_store->failNextFetch();
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("location"), QStringLiteral("Berlin")}});
    QTRY_COMPARE(m_controller->conflictItemId(), kTaskId);

    m_store->failNext(kConflictError);
    m_controller->setTaskPriority(kTaskId, kUserPriority);
    QTRY_VERIFY(!m_controller->testTaskSyncing(kTaskId));
    QCOMPARE(serverTodo()->summary(), QStringLiteral("beta"));
    QCOMPARE(serverTodo()->location(), QStringLiteral("Berlin"));
}

// The dialog asks about the title; the next edit clashes as well. Both are asked, both answers count.
void TaskControllerConflictTest::openQuestionSurvivesNextConflict()
{
    knowRevision();
    changeServer([](const KCalendarCore::Todo::Ptr &todo) {
        todo->setSummary(QStringLiteral("beta"));
    });
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);
    m_store->failNext(kConflictError);
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("summary"), QStringLiteral("gamma")}});
    QTRY_COMPARE(merge.size(), 1);
    QTRY_VERIFY(!m_controller->testTaskSyncing(kTaskId));

    changeServer([](const KCalendarCore::Todo::Ptr &todo) {
        todo->setLocation(QStringLiteral("Rome"));
    });
    m_store->failNext(kConflictError);
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("location"), QStringLiteral("Berlin")}});
    QTRY_COMPARE(merge.size(), 2);
    QCOMPARE(m_controller->mergeFields().size(), 2);

    m_controller->resolveMergeConflict({{QStringLiteral("summary"), QStringLiteral("user")},
                                        {QStringLiteral("location"), QStringLiteral("user")}});
    QTRY_COMPARE(serverTodo()->summary(), QStringLiteral("gamma"));
    QCOMPARE(serverTodo()->location(), QStringLiteral("Berlin"));
}

// Two questions about dates: "Mine" for the start is the start the dialog shows, not the one the older
// question about the due date came with.
void TaskControllerConflictTest::twoDateQuestionsAnswerApart()
{
    const auto march = [](int day) { return QDateTime(QDate(2030, 3, day), QTime(9, 0)); };
    knowRevision();
    const auto setDates = [march](int start, int due) {
        return [march, start, due](const KCalendarCore::Todo::Ptr &todo) {
            todo->setDtStart(march(start));
            todo->setDtDue(march(due));
        };
    };
    changeServer(setDates(1, 4));
    m_controller->testApplyExternalItem(m_store->item(kTaskId));
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);

    changeServer(setDates(1, 6));
    m_store->failNext(kConflictError);
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("dueDate"), march(2)}});
    QTRY_COMPARE(merge.size(), 1);
    changeServer(setDates(3, 6));
    m_store->failNext(kConflictError);
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("startDate"), march(5)}});
    QTRY_COMPARE(merge.size(), 2);
    QCOMPARE(m_controller->mergeFields().size(), 2);

    m_controller->resolveMergeConflict({{QStringLiteral("startDate"), QStringLiteral("user")},
                                        {QStringLiteral("dueDate"), QStringLiteral("server")}});
    QTRY_COMPARE(serverTodo()->dtStart().date(), march(5).date());
    QCOMPARE(serverTodo()->dtDue().date(), march(6).date());
}

void TaskControllerConflictTest::dateAnswerFitsAfterSecondConflict_data()
{
    QTest::addColumn<QString>("mineKey");
    QTest::addColumn<int>("mineDay");
    QTest::addColumn<QDate>("start");
    QTest::addColumn<QDate>("due");
    QTest::newRow("due date") << QStringLiteral("dueDate") << 12 << QDate(2030, 3, 10) << QDate(2030, 3, 12);
    QTest::newRow("start") << QStringLiteral("startDate") << 13 << QDate(2030, 3, 13) << QDate(2030, 3, 15);
}

// The other program moved the other date past ours: "Mine" takes both dates, also when another
// conflict followed before the answer.
void TaskControllerConflictTest::dateAnswerFitsAfterSecondConflict()
{
    QFETCH(QString, mineKey);
    QFETCH(int, mineDay);
    QFETCH(QDate, start);
    QFETCH(QDate, due);
    const auto march = [](int day) { return QDateTime(QDate(2030, 3, day), QTime(9, 0)); };
    knowRevision();
    changeServer([&](const KCalendarCore::Todo::Ptr &todo) {
        todo->setDtStart(march(10));
        todo->setDtDue(march(15));
    });
    m_controller->testApplyExternalItem(m_store->item(kTaskId));
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);

    changeServer([&](const KCalendarCore::Todo::Ptr &todo) {
        if (mineKey == QLatin1String("dueDate")) {
            todo->setDtStart(march(14));
        } else {
            todo->setDtDue(march(12));
        }
    });
    m_store->failNext(kConflictError);
    m_controller->updateTaskFull(kTaskId, {{mineKey, march(mineDay)}});
    QTRY_COMPARE(merge.size(), 1);
    QTRY_VERIFY(!m_controller->testTaskSyncing(kTaskId));

    changeServer([](const KCalendarCore::Todo::Ptr &todo) {
        todo->setPriority(kServerPriority);
    });
    m_store->failNext(kConflictError);
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("priority"), kUserPriority}});
    QTRY_COMPARE(merge.size(), 2);

    m_controller->resolveMergeConflict({{mineKey, QStringLiteral("user")}});
    QTRY_VERIFY(!m_controller->testTaskSyncing(kTaskId));
    QCOMPARE(serverTodo()->dtStart().date(), start);
    QCOMPARE(serverTodo()->dtDue().date(), due);
}

// An alarm another program adds while the dialog is open is not part of the question.
void TaskControllerConflictTest::laterAlarmSurvivesAnswer()
{
    knowRevision();
    changeServer([](const KCalendarCore::Todo::Ptr &todo) {
        TaskCalendar::setReminderMinutes(todo, 30);
    });
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);
    m_store->failNext(kConflictError);
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("reminderMinutes"), 60}});
    QTRY_COMPARE(merge.size(), 1);

    changeServer([](const KCalendarCore::Todo::Ptr &todo) {
        const KCalendarCore::Alarm::Ptr sound = todo->newAlarm();
        sound->setAudioAlarm(QStringLiteral("bell.ogg"));
        sound->setEndOffset(KCalendarCore::Duration(-300, KCalendarCore::Duration::Seconds));
        sound->setEnabled(true);
    });
    m_controller->testApplyExternalItem(m_store->item(kTaskId));
    m_controller->resolveMergeConflict({{QStringLiteral("reminder"), QStringLiteral("user")}});
    QTRY_COMPARE(TaskCalendar::reminderMinutesFromTodo(serverTodo()), 60);
    QCOMPARE(serverTodo()->alarms().size(), 2);
}

QVariantMap TaskControllerConflictTest::editorFields(const KCalendarCore::Todo::Ptr &todo)
{
    return {{QStringLiteral("summary"), todo->summary()},
            {QStringLiteral("description"), todo->description()},
            {QStringLiteral("location"), todo->location()},
            {QStringLiteral("section"), QString()},
            {QStringLiteral("allDay"), todo->allDay()},
            {QStringLiteral("priority"), todo->priority()},
            {QStringLiteral("categories"), todo->categories()},
            {QStringLiteral("completed"), todo->isCompleted()},
            {QStringLiteral("percentComplete"), todo->percentComplete()},
            {QStringLiteral("status"), int(todo->status())},
            {QStringLiteral("secrecy"), int(todo->secrecy())},
            {QStringLiteral("recurrencePreset"), QStringLiteral("none")},
            {QStringLiteral("reminderMinutes"), TaskCalendar::reminderMinutesFromTodo(todo)},
            {QStringLiteral("clearDue"), true},
            {QStringLiteral("clearStart"), true}};
}

// Another program's change arrives while the editor is open. The editor writes all its fields back.
void TaskControllerConflictTest::editorKeepsForeignChange()
{
    knowRevision();
    const QVariant opened = m_controller->editBase(kTaskId);
    QVariantMap fields = editorFields(serverTodo());
    fields[QStringLiteral("location")] = QStringLiteral("Berlin");
    changeServer([](const KCalendarCore::Todo::Ptr &todo) {
        todo->setSummary(QStringLiteral("beta"));
        TaskCalendar::setReminderMinutes(todo, 15);
    });
    m_controller->testApplyExternalItem(m_store->item(kTaskId));
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);

    QJSEngine engine; // the editor keeps it in a QML property
    m_controller->updateTaskFull(kTaskId, fields, engine.toScriptValue(opened).toVariant());
    QTRY_VERIFY(!m_controller->testTaskSyncing(kTaskId));
    QCOMPARE(serverTodo()->location(), QStringLiteral("Berlin"));
    QCOMPARE(serverTodo()->summary(), QStringLiteral("beta"));
    QCOMPARE(TaskCalendar::reminderMinutesFromTodo(serverTodo()), 15);
    QCOMPARE(merge.size(), 0);
}

// Both changed the title: asked, and "Mine" writes the one from the editor.
void TaskControllerConflictTest::editorAsksAboutAClash()
{
    knowRevision();
    const QVariant opened = m_controller->editBase(kTaskId);
    QVariantMap fields = editorFields(serverTodo());
    fields[QStringLiteral("summary")] = QStringLiteral("gamma");
    fields[QStringLiteral("location")] = QStringLiteral("Berlin");
    changeServer([](const KCalendarCore::Todo::Ptr &todo) {
        todo->setSummary(QStringLiteral("beta"));
    });
    m_controller->testApplyExternalItem(m_store->item(kTaskId));
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);

    m_controller->updateTaskFull(kTaskId, fields, opened);
    QCOMPARE(merge.size(), 1);
    QCOMPARE(m_controller->mergeFields().size(), 1);
    QTRY_VERIFY(!m_controller->testTaskSyncing(kTaskId));
    QCOMPARE(serverTodo()->summary(), QStringLiteral("beta"));
    QCOMPARE(serverTodo()->location(), QStringLiteral("Berlin"));

    m_controller->resolveMergeConflict({{QStringLiteral("summary"), QStringLiteral("user")}});
    QTRY_COMPARE(serverTodo()->summary(), QStringLiteral("gamma"));
    QCOMPARE(serverTodo()->location(), QStringLiteral("Berlin"));
}

void TaskControllerConflictTest::movedTaskRemindsAfterASnooze_data()
{
    QTest::addColumn<int>("minutes"); // the reminder before the snooze; -1: the snooze alone, as 0.9.0 left it
    QTest::newRow("15 minutes before") << 15;
    QTest::newRow("snooze only") << -1;
}

// The menu, the key T and a finished occurrence move the date without a word about alarms.
void TaskControllerConflictTest::movedTaskRemindsAfterASnooze()
{
    QFETCH(int, minutes);
    const QDateTime now = QDateTime::currentDateTime();
    Akonadi::Item item = m_store->item(kTaskId);
    const KCalendarCore::Todo::Ptr todo = item.payload<KCalendarCore::Todo::Ptr>();
    todo->setDtDue(now.addSecs(60));
    TaskCalendar::setReminderMinutes(todo, minutes);
    m_store->seedItem(item);
    knowRevision();

    m_controller->snoozeTask(kTaskId, QStringLiteral("tomorrow"));
    QTRY_VERIFY(!m_controller->testTaskSyncing(kTaskId));
    m_controller->rescheduleTask(kTaskId, QStringLiteral("next-week"));
    QTRY_VERIFY(!m_controller->testTaskSyncing(kTaskId));

    const QDateTime due = serverTodo()->dtDue();
    QVERIFY(due > now.addDays(1));
    QCOMPARE(TaskCalendar::nextReminderTime(serverTodo(), now), due.addSecs(-60 * qMax(0, minutes)));
}

void TaskControllerConflictTest::laterAlarmSurvivesSecondConflict_data()
{
    QTest::addColumn<bool>("soundFirst"); // there when asked and removed since, or added since
    QTest::newRow("added since") << false;
    QTest::newRow("removed since") << true;
}

// As above, but the question about the reminder stays open over a second conflict.
void TaskControllerConflictTest::laterAlarmSurvivesSecondConflict()
{
    QFETCH(bool, soundFirst);
    const auto addSound = [](const KCalendarCore::Todo::Ptr &todo) {
        const KCalendarCore::Alarm::Ptr sound = todo->newAlarm();
        sound->setAudioAlarm(QStringLiteral("bell.ogg"));
        sound->setEndOffset(KCalendarCore::Duration(-300, KCalendarCore::Duration::Seconds));
        sound->setEnabled(true);
    };
    knowRevision();
    changeServer([&](const KCalendarCore::Todo::Ptr &todo) {
        TaskCalendar::setReminderMinutes(todo, 30);
        if (soundFirst) {
            addSound(todo);
        }
    });
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);
    m_store->failNext(kConflictError);
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("reminderMinutes"), 60}});
    QTRY_COMPARE(merge.size(), 1);
    QTRY_VERIFY(!m_controller->testTaskSyncing(kTaskId));

    changeServer([&](const KCalendarCore::Todo::Ptr &todo) {
        todo->setPriority(9);
        if (soundFirst) {
            todo->removeAlarm(todo->alarms().constLast());
        } else {
            addSound(todo);
        }
    });
    m_store->failNext(kConflictError);
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("priority"), 1}});
    QTRY_COMPARE(merge.size(), 2);
    QCOMPARE(m_controller->mergeFields().size(), 2);

    m_controller->resolveMergeConflict({{QStringLiteral("reminder"), QStringLiteral("user")}});
    QTRY_COMPARE(TaskCalendar::reminderMinutesFromTodo(serverTodo()), 60);
    QCOMPARE(serverTodo()->alarms().size(), soundFirst ? 1 : 2);
}

void TaskControllerConflictTest::reloadAppliesFreshItem()
{
    changeServer(kServerPriority, kServerRevision);

    m_controller->reloadTask(kTaskId);

    QTRY_COMPARE_WITH_TIMEOUT(m_controller->testTaskPriority(kTaskId), kServerPriority, 2000);
    QCOMPARE(m_controller->testTaskRevision(kTaskId), kServerRevision);
}

void TaskControllerConflictTest::reloadClearsConflict()
{
    QSignalSpy merge(m_controller, &TaskController::mergeConflictAvailable);
    provokeFieldClash(merge);
    QCOMPARE(m_controller->conflictItemId(), kTaskId);

    m_controller->reloadTask(kTaskId);

    QTRY_COMPARE_WITH_TIMEOUT(m_controller->conflictItemId(), -1, 2000);
}

void TaskControllerConflictTest::revisionZeroRefetchesBeforeSubmit()
{
    knowRevision(0);
    QCOMPARE(m_controller->testTaskRevision(kTaskId), 0);
    changeServer(0, kServerRevision);
    QSignalSpy finished(m_store, &AbstractTaskStore::finished);

    m_controller->setTaskPriority(kTaskId, kUserPriority);

    // The submit waits for the fetch, which counts as a write on its way.
    QCOMPARE(finished.size(), 0);
    QCOMPARE(m_controller->testInflight(kTaskId), 1);

    waitFinished(finished, 1);
    QCOMPARE(m_store->item(kTaskId).revision(), kServerRevision + 1);
    QCOMPARE(m_controller->testTaskRevision(kTaskId), kServerRevision + 1);
}

// The fetch before the write brings another program's change with it.
void TaskControllerConflictTest::revisionZeroKeepsForeignChange()
{
    knowRevision(0);
    changeServer([](const KCalendarCore::Todo::Ptr &todo) {
        todo->setSummary(QStringLiteral("beta"));
    });
    m_controller->updateTaskFull(kTaskId, {{QStringLiteral("location"), QStringLiteral("Berlin")}});
    m_controller->setTaskPriority(kTaskId, kUserPriority);
    const int wanted = m_controller->testTaskPriority(kTaskId);
    QTRY_VERIFY(!m_controller->testTaskSyncing(kTaskId));
    QCOMPARE(serverTodo()->summary(), QStringLiteral("beta"));
    QCOMPARE(serverTodo()->location(), QStringLiteral("Berlin"));
    QCOMPARE(serverPriority(), wanted);
}

void TaskControllerConflictTest::revisionZeroRefetchFailureSubmitsAnyway()
{
    knowRevision(0);
    QSignalSpy finished(m_store, &AbstractTaskStore::finished);

    m_store->failNextFetch();
    m_controller->setTaskPriority(kTaskId, kUserPriority);
    waitFinished(finished, 1);

    QVERIFY(serverPriority() != 0);
}

QTEST_MAIN(TaskControllerConflictTest)
#include "taskcontroller_conflict_test.moc"
