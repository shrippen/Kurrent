#include "screens.h"

#include <QRegularExpression>
#include <QtTest>

// kurrent-tui screens: lines fit the terminal, sections and the triage card.
class TuiScreensTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void fitPadsAndCuts();
    void wideCharactersTakeTwoColumns();
    void japaneseScreenStaysInTheTerminal();
    void longHeaderIsCut();
    void focusScreenSectionsAndSelection();
    void stackScreenShowsTaskOrDone();

private:
    static QStringList plainLines(const QString &text)
    {
        QString plain = text;
        plain.remove(QRegularExpression(QStringLiteral("\x1b\\[[0-9;?]*[A-Za-z]")));
        return plain.split(QLatin1Char('\n'));
    }

    static Screens::Words words()
    {
        Screens::Words w;
        w.now = QStringLiteral("Now");
        w.soon = QStringLiteral("Soon");
        w.someday = QStringLiteral("Someday");
        w.empty = QStringLiteral("No open tasks");
        w.focusKeys = QStringLiteral("keys");
        w.stackTitle = QStringLiteral("Go through overdue");
        w.stackDone = QStringLiteral("Nothing overdue.");
        w.stackKeys = QStringLiteral("up|left right|down");
        return w;
    }
};

void TuiScreensTest::fitPadsAndCuts()
{
    QCOMPARE(Screens::fit(QStringLiteral("abc"), 5), QStringLiteral("abc  "));
    QCOMPARE(Screens::fit(QStringLiteral("abcdef"), 4), QStringLiteral("abc") + QChar(0x2026));
    QCOMPARE(Screens::fit(QStringLiteral("abc"), 0), QString());
}

// Japanese and Chinese characters fill two terminal columns: "予算" is 4 wide.
void TuiScreensTest::wideCharactersTakeTwoColumns()
{
    QCOMPARE(Screens::fit(QStringLiteral("予算"), 6), QStringLiteral("予算  "));
    QCOMPARE(Screens::fit(QStringLiteral("予算を確認"), 6), QStringLiteral("予算… "));
    QCOMPARE(Screens::fit(QStringLiteral("a予算を"), 6), QStringLiteral("a予算…"));
    QCOMPARE(Screens::cells(QStringLiteral("a予…")), 4);
    QCOMPARE(Screens::cells(QStringLiteral("✅⭐⚡❌⏰")), 10);
}

// A long date with a long state, as in Spanish: the state stays, the date is cut.
void TuiScreensTest::longHeaderIsCut()
{
    const Screens::Size size{60, 14};
    Screens::FocusModel focus;
    focus.title = QStringLiteral("martes, 22 de diciembre de 2026");
    focus.status = QStringLiteral("Akonadi no está en ejecución");
    const QString header = plainLines(Screens::focusScreen(focus, size, words())).first();
    QVERIFY2(Screens::cells(header) <= size.columns, qPrintable(header));
    QVERIFY2(header.endsWith(focus.status), qPrintable(header));
}

// No line may be wider than the terminal: it would wrap and push the screen up.
void TuiScreensTest::japaneseScreenStaysInTheTerminal()
{
    Screens::Row row;
    row.title = QStringLiteral("四半期の予算をもう一度確認して共有する");
    row.project = QStringLiteral("家のプロジェクト全体");
    row.dueLabel = QStringLiteral("23 日超過");
    row.due = Screens::Row::Due::Overdue;
    const Screens::Size size{60, 14};

    Screens::Words w = words();
    w.focusKeys = QStringLiteral("↑↓ 移動 · x 完了 · t 今日 · m 明日 · d いつか · a 追加 · / 検索 · g 期限切れ · q 終了");
    w.stackTitle = QStringLiteral("期限切れを順に確認");

    Screens::FocusModel focus;
    focus.title = QStringLiteral("2026年12月22日 火曜日");
    focus.status = QStringLiteral("読み込み中…");
    focus.now = {row, row};
    Screens::StackModel stack;
    stack.count = 2;
    stack.task = row;
    stack.overdue = row.dueLabel;

    const QStringList lines = plainLines(Screens::focusScreen(focus, size, w))
        + plainLines(Screens::stackScreen(stack, size, w));
    for (const QString &line : lines) {
        QVERIFY2(Screens::cells(line) <= size.columns, qPrintable(line));
    }
}

void TuiScreensTest::focusScreenSectionsAndSelection()
{
    Screens::FocusModel model;
    Screens::Row late;
    late.title = QStringLiteral("Rohschnitt Folge 4 an Northlight schicken");
    late.project = QStringLiteral("Harbour Lights");
    late.dueLabel = QStringLiteral("23 days late");
    late.due = Screens::Row::Due::Overdue;
    Screens::Row later = late;
    later.title = QStringLiteral("Drehplan Folge 6");
    later.due = Screens::Row::Due::Later;
    model.now = {late};
    model.soon = {later};
    model.selected = 1;
    model.title = QStringLiteral("Wednesday");

    const Screens::Size size{70, 16};
    const QString text = Screens::focusScreen(model, size, words());
    const QStringList lines = plainLines(text);

    QCOMPARE(lines.size(), size.rows);
    QVERIFY(lines.contains(QStringLiteral("NOW 1")));
    QVERIFY(lines.contains(QStringLiteral("SOON 1")));
    QVERIFY(lines.contains(QStringLiteral("SOMEDAY 0")));
    for (const QString &line : lines) {
        QVERIFY2(line.size() <= size.columns, qPrintable(line));
    }
    // The selected row (index 1: "Drehplan") is drawn inverted.
    QVERIFY(text.contains(QStringLiteral("\x1b[7m[ ] Drehplan")));
}

void TuiScreensTest::stackScreenShowsTaskOrDone()
{
    Screens::StackModel model;
    model.count = 3;
    model.task.title = QStringLiteral("Drehgenehmigung Landungsbrücken beantragen");
    model.task.project = QStringLiteral("Harbour Lights");
    model.overdue = QStringLiteral("25 days overdue");

    const Screens::Size size{60, 20};
    QStringList lines = plainLines(Screens::stackScreen(model, size, words()));
    QCOMPARE(lines.size(), size.rows);
    QVERIFY(lines.at(3).endsWith(QStringLiteral("1 / 3")));
    QVERIFY(std::any_of(lines.cbegin(), lines.cend(), [](const QString &l) { return l.trimmed() == QStringLiteral("25 days overdue"); }));

    model.count = 0;
    lines = plainLines(Screens::stackScreen(model, size, words()));
    QVERIFY(std::any_of(lines.cbegin(), lines.cend(), [](const QString &l) { return l.trimmed() == QStringLiteral("Nothing overdue."); }));
}

QTEST_GUILESS_MAIN(TuiScreensTest)
#include "tui_screens_test.moc"
