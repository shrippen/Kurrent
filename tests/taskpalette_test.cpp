#include "taskpalette.h"

#include <QtTest>

namespace
{
enum class State { Open, Done };

TaskEntry task(const QString &summary, const QDate &due = QDate(), State state = State::Open)
{
    static qint64 nextId = 1;
    TaskEntry t;
    t.itemId = nextId++;
    t.summary = summary;
    t.completed = state == State::Done;
    if (due.isValid()) {
        t.dueDate = QDateTime(due, QTime(0, 0));
    }
    return t;
}

QStringList titles(const TaskPalette::Result &result)
{
    QStringList out;
    for (const TaskEntry &t : result.tasks) {
        out.append(t.summary);
    }
    return out;
}
} // namespace

class TaskPaletteTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void ranksSameStartWordInside();
    void sameTitleIgnoresCaseAndAccents();
    void completedIsNotTheSameTitle();
    void emptyTitleFindsNothing();
    void tiesByDueThenTitle();
    void atMostEight();
};

void TaskPaletteTest::ranksSameStartWordInside()
{
    const auto found = TaskPalette::search({task(QStringLiteral("Vermüllt")), task(QStringLiteral("Gelben Müll holen")),
                                            task(QStringLiteral("Mülltonne")), task(QStringLiteral("Müll")),
                                            task(QStringLiteral("Bank"))},
                                           QStringLiteral("müll"));
    QCOMPARE(titles(found), QStringList({QStringLiteral("Müll"), QStringLiteral("Mülltonne"),
                                         QStringLiteral("Gelben Müll holen"), QStringLiteral("Vermüllt")}));
    QVERIFY(found.exists);
}

void TaskPaletteTest::sameTitleIgnoresCaseAndAccents()
{
    const auto found = TaskPalette::search({task(QStringLiteral("Müll  rausbringen"))}, QStringLiteral("MULL rausbringen"));
    QCOMPARE(found.tasks.size(), 1);
    QVERIFY(found.exists);
    QVERIFY(!TaskPalette::search({task(QStringLiteral("Müll rausbringen"))}, QStringLiteral("Müll")).exists);
    // The marks on kana are no accents: a key (かぎ) is no oyster (かき).
    QVERIFY(!TaskPalette::search({task(QStringLiteral("かき"))}, QStringLiteral("かぎ")).exists);
    QVERIFY(TaskPalette::search({task(QStringLiteral("かぎ"))}, QStringLiteral("かぎ")).exists);
}

void TaskPaletteTest::completedIsNotTheSameTitle()
{
    const auto found = TaskPalette::search({task(QStringLiteral("Bank"), QDate(), State::Done)}, QStringLiteral("bank"));
    QVERIFY(!found.exists);
}

void TaskPaletteTest::emptyTitleFindsNothing()
{
    QVERIFY(TaskPalette::search({task(QStringLiteral("Bank"))}, QString()).tasks.isEmpty());
    QVERIFY(TaskPalette::search({task(QStringLiteral("Bank"))}, QStringLiteral("  ")).tasks.isEmpty());
}

void TaskPaletteTest::tiesByDueThenTitle()
{
    const auto found = TaskPalette::search({task(QStringLiteral("Call c")), task(QStringLiteral("Call b"), QDate(2026, 12, 9)),
                                            task(QStringLiteral("Call a")), task(QStringLiteral("Call d"), QDate(2026, 12, 2))},
                                           QStringLiteral("call"));
    QCOMPARE(titles(found), QStringList({QStringLiteral("Call d"), QStringLiteral("Call b"),
                                         QStringLiteral("Call a"), QStringLiteral("Call c")}));
}

void TaskPaletteTest::atMostEight()
{
    QList<TaskEntry> many;
    for (int i = 0; i < 12; ++i) {
        many.append(task(QStringLiteral("Mail %1").arg(i)));
    }
    QCOMPARE(TaskPalette::search(many, QStringLiteral("mail")).tasks.size(), 8);
}

QTEST_GUILESS_MAIN(TaskPaletteTest)

#include "taskpalette_test.moc"
