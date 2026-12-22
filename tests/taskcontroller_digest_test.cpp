#include "akonadiloader.h"
#include "sharedsettings.h"
#include "taskcontroller.h"

#include <Akonadi/Collection>

#include <KCalendarCore/Todo>

#include <QQmlPropertyMap>
#include <QStandardPaths>
#include <QTest>

#ifdef KURRENT_HAS_NOTIFICATIONS
#include <KNotification>
#endif

namespace {

constexpr qint64 kInbox = 10;
constexpr qint64 kWork = 20;

const QDate kToday(2026, 12, 22);

}

// Two widgets in one process; their reminders scan with a set clock and a recorded sender.
class TaskDigestTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();

    void oncePerDayForTwoWidgets();
    void countsLikeTheSidebar();
    void quietHoursDelay();
    void waitsForTheTasks();
    void notBeforeAkonadiLoaded();
    void offMeansNone();
    void nothingDueMarksTheDay();
    void everyNotificationNamesKurrent();
    void onlyWidgetsSend();

private:
    TaskReminders *addWidget();
    TaskReminders *hook(TaskController *controller);
    void scan(TaskReminders *reminders, const QTime &time);
    void addTask(const QDate &due, qint64 collectionId = kInbox);

    QList<TaskController *> m_controllers;
    QList<QQmlPropertyMap *> m_configs;
    QDateTime m_now;
    QStringList m_sent;
    qint64 m_nextId = 1;
    bool m_loaded = true;
};

void TaskDigestTest::initTestCase()
{
    // SharedSettings::instance() then lives in ~/.qttest, never the user's kurrentrc.
    QStandardPaths::setTestModeEnabled(true);
}

void TaskDigestTest::init()
{
    SharedSettings::instance()->resetToDefaults();
    SharedSettings::instance()->setDigestDay(QDate());
    m_sent.clear();
    m_loaded = true;
}

void TaskDigestTest::cleanup()
{
    for (TaskController *controller : std::as_const(m_controllers)) {
        controller->resetSharedStateForTest();
    }
    qDeleteAll(m_controllers);
    qDeleteAll(m_configs);
    m_controllers.clear();
    m_configs.clear();
}

// Inside plasmashell the default component is Plasma, whose notifyrc has none of our events.
void TaskDigestTest::everyNotificationNamesKurrent()
{
#ifdef KURRENT_HAS_NOTIFICATIONS
    TaskReminders *reminders = addWidget();
    reminders->notify(1, QStringLiteral("Call the bank"), QDateTime(kToday, QTime(9, 0)));
    reminders->announceDigest(1, 0);
    QVERIFY(reminders->sendTest(QStringLiteral("Test"), QStringLiteral("text")));

    const auto sent = reminders->findChildren<KNotification *>();
    QCOMPARE(sent.size(), 3);
    for (const KNotification *notification : sent) {
        QCOMPARE(notification->componentName(), QStringLiteral("kurrent"));
    }
#else
    QSKIP("built without KNotifications");
#endif
}

// Clock and sender are the test's; who may send and what is available stay the controller's.
TaskReminders *TaskDigestTest::hook(TaskController *controller)
{
    m_controllers.append(controller);
    controller->setAkonadiAvailableForTest(true);

    auto *reminders = controller->findChild<TaskReminders *>();
    reminders->m_host.now = [this] { return m_now; };
    reminders->m_host.loaded = [this] { return m_loaded; };
    reminders->m_host.announce = [this](int today, int overdue) {
        m_sent.append(QStringLiteral("%1/%2").arg(today).arg(overdue));
    };
    return reminders;
}

TaskReminders *TaskDigestTest::addWidget()
{
    auto *config = new QQmlPropertyMap;
    const QVariantMap defaults = SharedSettings::instance()->values();
    for (auto it = defaults.cbegin(); it != defaults.cend(); ++it) {
        config->insert(it.key(), it.value());
    }
    m_configs.append(config);

    auto *controller = new TaskController;
    controller->startSession(config);
    return hook(controller);
}

void TaskDigestTest::scan(TaskReminders *reminders, const QTime &time)
{
    m_now = QDateTime(kToday, time);
    reminders->check();
}

void TaskDigestTest::addTask(const QDate &due, qint64 collectionId)
{
    KCalendarCore::Todo::Ptr todo(new KCalendarCore::Todo);
    todo->setUid(QStringLiteral("digest-%1").arg(m_nextId));
    todo->setSummary(todo->uid());
    todo->setDtDue(QDateTime(due, QTime(12, 0)));
    m_controllers.first()->installTestTodo(m_nextId++, todo, collectionId);
}

void TaskDigestTest::oncePerDayForTwoWidgets()
{
    TaskReminders *first = addWidget();
    TaskReminders *second = addWidget();
    addTask(kToday);

    scan(first, QTime(7, 59));
    QVERIFY(m_sent.isEmpty());

    scan(first, QTime(8, 0));
    scan(second, QTime(8, 0));
    scan(first, QTime(8, 1));
    scan(second, QTime(8, 1));

    QCOMPARE(m_sent, QStringList{QStringLiteral("1/0")});
    QCOMPARE(SharedSettings::instance()->digestDay(), kToday);
}

void TaskDigestTest::countsLikeTheSidebar()
{
    TaskReminders *reminders = addWidget();
    // A hidden project leaves the sidebar, its tasks stay in the view counts and here.
    SharedSettings::instance()->store(QStringLiteral("hiddenProjects"), QString::number(kWork));
    addTask(kToday);
    addTask(kToday);
    addTask(kToday, kWork);
    addTask(kToday.addDays(-1));
    addTask(kToday.addDays(-9));
    addTask(kToday.addDays(1));
    KCalendarCore::Todo::Ptr done(new KCalendarCore::Todo);
    done->setUid(QStringLiteral("digest-done"));
    done->setDtDue(QDateTime(kToday, QTime(12, 0)));
    done->setCompleted(true);
    m_controllers.first()->installTestTodo(m_nextId++, done, kInbox);

    scan(reminders, QTime(8, 0));

    QCOMPARE(m_sent, QStringList{QStringLiteral("3/2")});
}

void TaskDigestTest::quietHoursDelay()
{
    TaskReminders *reminders = addWidget();
    SharedSettings::instance()->store(QStringLiteral("quietHoursStart"), 7);
    SharedSettings::instance()->store(QStringLiteral("quietHoursEnd"), 10);
    SharedSettings::instance()->store(QStringLiteral("quietHoursEnabled"), true);
    addTask(kToday);

    scan(reminders, QTime(8, 30));
    QVERIFY(m_sent.isEmpty());
    QVERIFY(!SharedSettings::instance()->digestDay().isValid());

    scan(reminders, QTime(10, 0));
    QCOMPARE(m_sent.size(), 1);
}

void TaskDigestTest::waitsForTheTasks()
{
    TaskReminders *reminders = addWidget();
    m_loaded = false;

    scan(reminders, QTime(8, 0));
    QVERIFY(m_sent.isEmpty());
    QVERIFY(!SharedSettings::instance()->digestDay().isValid());

    m_loaded = true;
    addTask(kToday);
    scan(reminders, QTime(8, 1));
    QCOMPARE(m_sent.size(), 1);
}

// Without the test's stand-in: Akonadi is reachable, but no tasks have been read yet.
void TaskDigestTest::notBeforeAkonadiLoaded()
{
    TaskController controller;
    controller.setAkonadiAvailableForTest(true);

    QVERIFY(!controller.findChild<TaskReminders *>()->m_host.loaded());
}

void TaskDigestTest::offMeansNone()
{
    TaskReminders *reminders = addWidget();
    addTask(kToday);

    SharedSettings::instance()->store(QStringLiteral("digestEnabled"), false);
    scan(reminders, QTime(8, 0));
    SharedSettings::instance()->store(QStringLiteral("digestEnabled"), true);
    SharedSettings::instance()->store(QStringLiteral("notificationsEnabled"), false);
    scan(reminders, QTime(8, 1));

    QVERIFY(m_sent.isEmpty());
    QVERIFY(!SharedSettings::instance()->digestDay().isValid());
}

void TaskDigestTest::nothingDueMarksTheDay()
{
    TaskReminders *reminders = addWidget();
    addTask(kToday.addDays(1));

    scan(reminders, QTime(8, 0));
    QVERIFY(m_sent.isEmpty());
    QCOMPARE(SharedSettings::instance()->digestDay(), kToday);
}

// Settings pages have no session; the terminal program has no session services.
void TaskDigestTest::onlyWidgetsSend()
{
    TaskReminders *page = hook(new TaskController);
    addTask(kToday);
    scan(page, QTime(8, 0));

    TaskController::setSessionServices(TaskController::SessionServices::Off);
    TaskReminders *terminal = addWidget();
    scan(terminal, QTime(8, 1));
    TaskController::setSessionServices(TaskController::SessionServices::On);

    // install.sh runs the smoke test on the user's own settings: it must not use up the day.
    TaskReminders *smoke = addWidget();
    qputenv("KURRENT_SMOKE", "1");
    scan(smoke, QTime(8, 2));
    qunsetenv("KURRENT_SMOKE");

    QVERIFY(m_sent.isEmpty());
    QVERIFY(!SharedSettings::instance()->digestDay().isValid());
}

QTEST_MAIN(TaskDigestTest)
#include "taskcontroller_digest_test.moc"
