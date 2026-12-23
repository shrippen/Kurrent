#include "memorytaskstore.h"
#include "sharedsettings.h"
#include "taskcontroller.h"

#include <Akonadi/Collection>

#include <KCalendarCore/Todo>

#include <QCoreApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExpression>
#include <QQmlPropertyMap>
#include <QStandardPaths>
#include <QSignalSpy>
#include <QScopeGuard>
#include <QSemaphore>
#include <QTest>
#include <QThreadPool>

class TaskControllerEditorTest : public QObject
{
    Q_OBJECT

public:
    static void initMain();

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();

    void editorCreateGoesThroughStore();
    void snapshotCarriesMeetingDetails();
    void quickEntryStartsASeries();
    void editorGetsTheSeriesDay();
    void paletteFindsOpenTasksOnly();

private:
    Akonadi::Collection makeCollection(qint64 id, const QString &name) const;
    void waitStore(QSignalSpy &spy, int count = 1);

    TaskController *m_controller = nullptr;
    MemoryTaskStore *m_store = nullptr;
};

Akonadi::Collection TaskControllerEditorTest::makeCollection(qint64 id, const QString &name) const
{
    Akonadi::Collection collection(id);
    collection.setName(name);
    collection.setContentMimeTypes({QString::fromLatin1(KCalendarCore::Todo::todoMimeType())});
    collection.setRights(Akonadi::Collection::CanCreateItem
                         | Akonadi::Collection::CanChangeItem
                         | Akonadi::Collection::CanDeleteItem);
    return collection;
}

void TaskControllerEditorTest::waitStore(QSignalSpy &spy, int count)
{
    while (spy.size() < count) {
        QVERIFY(spy.wait(1000));
    }
}

// Before the application: a system that writes the day first.
void TaskControllerEditorTest::initMain()
{
    qputenv("LC_ALL", "");
    qputenv("LC_TIME", "en_GB.UTF-8");
}

void TaskControllerEditorTest::initTestCase()
{
    // SharedSettings::instance() then lives in ~/.qttest, never the user's kurrentrc.
    QStandardPaths::setTestModeEnabled(true);
}

void TaskControllerEditorTest::init()
{
    qRegisterMetaType<AbstractTaskStore::Result>();
    m_controller = new TaskController;
    m_controller->resetSharedStateForTest();
    m_store = new MemoryTaskStore;
    m_controller->setTaskStore(m_store);
    m_controller->setAkonadiAvailableForTest(true);
    m_controller->installTestCollections({
        makeCollection(10, QStringLiteral("Inbox")),
        makeCollection(20, QStringLiteral("Work")),
    });
}

void TaskControllerEditorTest::cleanup()
{
    if (m_controller) {
        m_controller->resetSharedStateForTest();
        delete m_controller;
        m_controller = nullptr;
        m_store = nullptr;
    }
}

void TaskControllerEditorTest::editorCreateGoesThroughStore()
{
    const QDate today = QDate::currentDate();
    QSignalSpy spy(m_store, &AbstractTaskStore::finished);

    m_controller->createTaskFull({
        {QStringLiteral("summary"), QStringLiteral("  from editor  ")},
        {QStringLiteral("description"), QStringLiteral("notes")},
        {QStringLiteral("location"), QStringLiteral("Office")},
        {QStringLiteral("priority"), 3},
        {QStringLiteral("categories"), QStringList{QStringLiteral("a"), QStringLiteral("b")}},
        {QStringLiteral("startDate"), QDateTime(today, QTime(8, 0))},
        {QStringLiteral("dueDate"), QDateTime(today, QTime(9, 30))},
        {QStringLiteral("allDay"), false},
        {QStringLiteral("status"), static_cast<int>(KCalendarCore::Incidence::StatusInProcess)},
        {QStringLiteral("secrecy"), static_cast<int>(KCalendarCore::Incidence::SecrecyPrivate)},
        {QStringLiteral("percentComplete"), 40},
        {QStringLiteral("recurrencePreset"), QStringLiteral("weekly")},
        {QStringLiteral("section"), QStringLiteral("Phase 1")},
        {QStringLiteral("reminderMinutes"), 15},
        {QStringLiteral("collectionId"), 20},
    });

    waitStore(spy);
    QVERIFY(spy.size() == 1);
    auto result = spy.takeFirst().at(0).value<AbstractTaskStore::Result>();
    QVERIFY(result.ok);
    QCOMPARE(result.kind, AbstractTaskStore::Kind::Create);
    const qint64 id = result.item.id();
    QVERIFY(id > 0);
    QVERIFY(m_controller->testTaskExists(id));
    QCOMPARE(m_controller->testTaskCollectionId(id), 20);
    QCOMPARE(m_controller->testTaskSummary(id), QStringLiteral("from editor"));
    QCOMPARE(m_controller->testTaskLocation(id), QStringLiteral("Office"));
    QCOMPARE(m_controller->testTaskPriority(id), 3);
    QCOMPARE(m_controller->testTaskCategories(id), (QStringList{QStringLiteral("a"), QStringLiteral("b")}));
    QCOMPARE(m_controller->testTaskStatus(id), static_cast<int>(KCalendarCore::Incidence::StatusInProcess));
    QCOMPARE(m_controller->testTaskSecrecy(id), static_cast<int>(KCalendarCore::Incidence::SecrecyPrivate));
    QCOMPARE(m_controller->testTaskDue(id).toLocalTime(), QDateTime(today, QTime(9, 30)));

    const QVariantMap snap = m_controller->taskSnapshotById(id);
    QCOMPARE(snap.value(QStringLiteral("description")).toString(), QStringLiteral("notes"));
    QCOMPARE(snap.value(QStringLiteral("startDate")).toDateTime().toLocalTime(), QDateTime(today, QTime(8, 0)));
    QCOMPARE(snap.value(QStringLiteral("percentComplete")).toInt(), 40);
    QCOMPARE(snap.value(QStringLiteral("progressBand")).toString(), QStringLiteral("26-50"));
    QCOMPARE(snap.value(QStringLiteral("recurrencePreset")).toString(), QStringLiteral("weekly"));
    QCOMPARE(snap.value(QStringLiteral("section")).toString(), QStringLiteral("Phase 1"));
    QCOMPARE(snap.value(QStringLiteral("reminderMinutes")).toInt(), 15);
}

// The inspector and the full editor read link, attendees and map from the snapshot.
void TaskControllerEditorTest::snapshotCarriesMeetingDetails()
{
    KCalendarCore::Todo::Ptr todo(new KCalendarCore::Todo);
    todo->setUid(QStringLiteral("meeting"));
    todo->setSummary(QStringLiteral("meeting"));
    todo->setLocation(QStringLiteral("https://meet.example.org/room"));
    todo->addAttendee(KCalendarCore::Attendee(QStringLiteral("Ada"), QStringLiteral("ada@example.org")));
    todo->setGeoLatitude(52.5f);
    todo->setGeoLongitude(13.4f);
    m_controller->installTestTodo(1, todo, 10);

    const QVariantMap snapshot = m_controller->taskSnapshotById(1);
    QCOMPARE(snapshot.value(QStringLiteral("joinUrl")).toString(), QStringLiteral("https://meet.example.org/room"));
    QCOMPARE(snapshot.value(QStringLiteral("attendees")).toStringList(), QStringList{QStringLiteral("Ada")});
    QVERIFY(snapshot.value(QStringLiteral("geoUrl")).toString().startsWith(QStringLiteral("https://www.openstreetmap.org/")));
}

// "every monday" typed in the quick entry: one weekly task, and the editor's "Repeat" says so.
void TaskControllerEditorTest::quickEntryStartsASeries()
{
    QSignalSpy spy(m_store, &AbstractTaskStore::finished);
    m_controller->createTask(QStringLiteral("Bins every monday"), 10);
    QTRY_COMPARE(spy.size(), 1);

    const qint64 id = spy.first().first().value<AbstractTaskStore::Result>().item.id();
    const QVariantMap bins = m_controller->taskSnapshotById(id);
    QCOMPARE(bins.value(QStringLiteral("summary")).toString(), QStringLiteral("Bins"));
    QCOMPARE(bins.value(QStringLiteral("recurrencePreset")).toString(), QStringLiteral("weekly"));
    QCOMPARE(bins.value(QStringLiteral("dueDate")).toDateTime().date().dayOfWeek(), int(Qt::Monday));
}

// "Open full editor" takes the same day as Enter: a series needs one.
void TaskControllerEditorTest::editorGetsTheSeriesDay()
{
    const QVariantMap parsed = m_controller->parseQuickAdd(QStringLiteral("Review every week"), QStringLiteral("en_US"), {});
    QCOMPARE(parsed.value(QStringLiteral("recurrence")).toString(), QStringLiteral("weekly"));
    QCOMPARE(parsed.value(QStringLiteral("due")).toDateTime().date(), QDate::currentDate());
    QVERIFY(parsed.value(QStringLiteral("allDay")).toBool());

    // The system's date order reaches the parser, whatever the language of the interface.
    const QVariantMap dated = m_controller->parseQuickAdd(QStringLiteral("Dentist 5/4"), QStringLiteral("en_US"), {});
    QCOMPARE(dated.value(QStringLiteral("due")).toDateTime().date().month(), 4);

    const QVariantMap single = m_controller->parseQuickAdd(QStringLiteral("Review"), QStringLiteral("en_US"), {});
    QVERIFY(!single.value(QStringLiteral("due")).toDateTime().isValid());
}

void TaskControllerEditorTest::paletteFindsOpenTasksOnly()
{
    m_controller->installTestTask(1, QStringLiteral("Call the bank"), 10);
    m_controller->installTestTask(2, QStringLiteral("Call mum"), 10);
    m_controller->setTaskCompleted(2, true);

    const QVariantMap found = m_controller->paletteMatches(QStringLiteral("call"));
    const QVariantList tasks = found.value(QStringLiteral("tasks")).toList();
    QCOMPARE(tasks.size(), 1);
    QCOMPARE(tasks.first().toMap().value(QStringLiteral("itemId")).toLongLong(), 1);
    QCOMPARE(found.value(QStringLiteral("exists")).toBool(), false);
    QVERIFY(m_controller->paletteMatches(QStringLiteral("call the BANK")).value(QStringLiteral("exists")).toBool());
}

QTEST_MAIN(TaskControllerEditorTest)
#include "taskcontroller_editor_test.moc"
