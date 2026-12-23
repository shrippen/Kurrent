#include "sharedsettings.h"
#include "taskcontroller.h"

#include <Akonadi/Collection>

#include <KCalendarCore/Todo>

#include <QQmlPropertyMap>
#include <QStandardPaths>
#include <QTest>

namespace {

constexpr qint64 kInbox = 10;
constexpr qint64 kWork = 20;
constexpr qint64 kReadOnly = 30;

}

// The controller's side of the Focus layout: the setting, its rows and its chips.
class TaskFocusTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();

    void layoutReachesKurrentrc();
    void rowsIgnoreTheSidebar();
    void chipsListEveryEnabledList();

private:
    Akonadi::Collection makeCollection(qint64 id, const QString &name, Akonadi::Collection::Rights rights) const;
    void addTask(qint64 id, const QString &summary, const QDate &due, qint64 collectionId);
    QStringList rows(const QString &search, qint64 collectionId) const;

    TaskController *m_controller = nullptr;
};

Akonadi::Collection TaskFocusTest::makeCollection(qint64 id, const QString &name,
                                                  Akonadi::Collection::Rights rights) const
{
    Akonadi::Collection collection(id);
    collection.setName(name);
    collection.setContentMimeTypes({QString::fromLatin1(KCalendarCore::Todo::todoMimeType())});
    collection.setRights(rights);
    return collection;
}

void TaskFocusTest::addTask(qint64 id, const QString &summary, const QDate &due, qint64 collectionId)
{
    KCalendarCore::Todo::Ptr todo(new KCalendarCore::Todo);
    todo->setSummary(summary);
    if (due.isValid()) {
        todo->setDtDue(QDateTime(due, QTime(0, 0)));
        todo->setAllDay(true);
    }
    m_controller->installTestTodo(id, todo, collectionId);
}

// "horizon:summary" per row.
QStringList TaskFocusTest::rows(const QString &search, qint64 collectionId) const
{
    QStringList out;
    const QVariantList list = m_controller->focusRows(search, collectionId);
    for (const QVariant &row : list) {
        const QVariantMap map = row.toMap();
        out.append(map.value(QStringLiteral("horizon")).toString() + QLatin1Char(':')
                   + map.value(QStringLiteral("summary")).toString());
    }
    return out;
}

void TaskFocusTest::initTestCase()
{
    // SharedSettings::instance() then lives in ~/.qttest, never the user's kurrentrc.
    QStandardPaths::setTestModeEnabled(true);
}

void TaskFocusTest::init()
{
    SharedSettings::instance()->resetToDefaults();
    m_controller = new TaskController;
    m_controller->resetSharedStateForTest();
    m_controller->setAkonadiAvailableForTest(true);
    const auto writable = Akonadi::Collection::CanCreateItem | Akonadi::Collection::CanChangeItem;
    m_controller->installTestCollections({
        makeCollection(kInbox, QStringLiteral("Inbox"), writable),
        makeCollection(kWork, QStringLiteral("Work"), writable),
        makeCollection(kReadOnly, QStringLiteral("Shared"), Akonadi::Collection::ReadOnly),
    });
}

void TaskFocusTest::cleanup()
{
    m_controller->resetSharedStateForTest();
    delete m_controller;
    m_controller = nullptr;
}

void TaskFocusTest::layoutReachesKurrentrc()
{
    const QString key = QStringLiteral("layout");
    QCOMPARE(SharedSettings::instance()->values().value(key).toString(), QStringLiteral("classic"));

    QQmlPropertyMap config;
    const QVariantMap defaults = SharedSettings::instance()->defaults();
    for (auto it = defaults.cbegin(); it != defaults.cend(); ++it) {
        config.insert(it.key(), it.value());
    }
    m_controller->startSession(&config);
    m_controller->storeSetting(key, QStringLiteral("focus"));

    QCOMPARE(SharedSettings::instance()->values().value(key).toString(), QStringLiteral("focus"));
    QCOMPARE(config.value(key).toString(), QStringLiteral("focus"));
}

void TaskFocusTest::rowsIgnoreTheSidebar()
{
    const QDate today = QDate::currentDate();
    addTask(1, QStringLiteral("someday"), QDate(), kInbox);
    addTask(2, QStringLiteral("late"), today.addDays(-2), kWork);
    addTask(3, QStringLiteral("soon"), today.addDays(3), kInbox);
    m_controller->setSelectedCollectionId(kInbox);
    m_controller->setSelectedLabel(QStringLiteral("none-has-it"));
    m_controller->setSearchQuery(QStringLiteral("zzz"));
    m_controller->setCurrentView(QStringLiteral("completed"));

    QCOMPARE(rows(QString(), -1),
             (QStringList{QStringLiteral("now:late"), QStringLiteral("soon:soon"), QStringLiteral("someday:someday")}));
    QCOMPARE(rows(QString(), kWork), QStringList{QStringLiteral("now:late")});
    QCOMPARE(rows(QStringLiteral("soon"), -1), QStringList{QStringLiteral("soon:soon")});
    QCOMPARE(m_controller->focusRows(QString(), -1).first().toMap().value(QStringLiteral("overdueDays")).toInt(), 2);
    // Asking changes nothing for the classic frame.
    QCOMPARE(m_controller->selectedCollectionId(), kInbox);
}

void TaskFocusTest::chipsListEveryEnabledList()
{
    const auto names = [this] {
        QStringList out;
        const QVariantList choices = m_controller->projectChoices(-1, QStringLiteral("enabled"));
        for (const QVariant &choice : choices) {
            out.append(choice.toMap().value(QStringLiteral("name")).toString());
        }
        return out;
    };
    QCOMPARE(names(), (QStringList{QStringLiteral("Inbox"), QStringLiteral("Work"), QStringLiteral("Shared")}));

    SharedSettings::instance()->store(QStringLiteral("hiddenProjects"), QString::number(kWork));
    QCOMPARE(names(), (QStringList{QStringLiteral("Inbox"), QStringLiteral("Shared")}));
}

QTEST_GUILESS_MAIN(TaskFocusTest)
#include "taskcontroller_focus_test.moc"
