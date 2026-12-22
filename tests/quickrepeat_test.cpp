#include "taskcalendar.h"
#include "tasklogic.h"

#include <KCalendarCore/ICalFormat>
#include <KCalendarCore/Recurrence>

#include <QTest>

// Quick entry: "every Monday" down to the rule other calendar programs read.
class QuickRepeatTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void rules_data();
    void rules();
    void titles_data();
    void titles();
    void passedTimeStartsNextWeek();
    void labelsAndPriorityStillCount();
    void spanCoversThePhrase();
    void noSuggestionInTheRule();

private:
    static TaskLogic::QuickAdd parse(const QString &text, const QString &locale, const QTime &now = QTime(9, 0))
    {
        TaskLogic::QuickAddContext context;
        context.uiLanguage = locale;
        return TaskLogic::parseQuickAdd(text, QDate(2026, 12, 22), now, context); // a Tuesday
    }
};

void QuickRepeatTest::rules_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("locale");
    QTest::addColumn<QString>("title");
    QTest::addColumn<QDate>("due");
    QTest::addColumn<QString>("rule");

    const QString de = QStringLiteral("de_DE");
    const QString us = QStringLiteral("en_US");
    const QString es = QStringLiteral("es_ES");
    const QString fr = QStringLiteral("fr_FR");
    const QString ja = QStringLiteral("ja_JP");
    const QString zh = QStringLiteral("zh_CN");
    const QDate today(2026, 12, 22);
    const QDate monday(2026, 12, 28);
    const QString daily = QStringLiteral("RRULE:FREQ=DAILY");
    const QString weekly = QStringLiteral("RRULE:FREQ=WEEKLY");
    const QString monthly = QStringLiteral("RRULE:FREQ=MONTHLY;BYMONTHDAY=22");
    const QString yearly = QStringLiteral("RRULE:FREQ=YEARLY;BYMONTH=12;BYMONTHDAY=22");

    QTest::newRow("en day") << "Water plants every day" << us << "Water plants" << today << daily;
    QTest::newRow("en week") << "every week Review" << us << "Review" << today << weekly;
    QTest::newRow("en monday") << "Bins every Monday" << us << "Bins" << monday << weekly;
    QTest::newRow("en today's weekday") << "Bins every Tuesday" << us << "Bins" << today << weekly;
    QTest::newRow("en month") << "Rent every month" << us << "Rent" << today << monthly;
    QTest::newRow("en year") << "Tax every year" << us << "Tax" << today << yearly;
    QTest::newRow("en in de") << "Rent every month" << de << "Rent" << today << monthly;
    QTest::newRow("de day") << "Jeden Tag gießen" << de << "gießen" << today << daily;
    QTest::newRow("de week") << "jede Woche Bericht" << de << "Bericht" << today << weekly;
    QTest::newRow("de monday") << "Müll jeden Montag" << de << "Müll" << monday << weekly;
    QTest::newRow("de month") << "Miete jeden Monat" << de << "Miete" << today << monthly;
    QTest::newRow("de year") << "TÜV jedes Jahr" << de << "TÜV" << today << yearly;
    QTest::newRow("de month from a date") << "Miete jeden Monat 1.1." << de << "Miete" << QDate(2027, 1, 1)
                                          << "RRULE:FREQ=MONTHLY;BYMONTHDAY=1";
    QTest::newRow("de weekday and its date") << "Müll jeden Montag 4.1." << de << "Müll" << QDate(2027, 1, 4) << weekly;
    QTest::newRow("de week from a weekday") << "Müll jede Woche Montag" << de << "Müll" << monday << weekly;
    QTest::newRow("es day") << "Regar todos los días" << es << "Regar" << today << daily;
    QTest::newRow("es week") << "Informe cada semana" << es << "Informe" << today << weekly;
    QTest::newRow("es monday") << "Basura cada lunes" << es << "Basura" << monday << weekly;
    QTest::newRow("es mondays") << "Basura todos los lunes" << es << "Basura" << monday << weekly;
    QTest::newRow("es month") << "Alquiler cada mes" << es << "Alquiler" << today << monthly;
    QTest::newRow("es year") << "Impuestos cada año" << es << "Impuestos" << today << yearly;
    QTest::newRow("fr day") << "Arroser tous les jours" << fr << "Arroser" << today << daily;
    QTest::newRow("fr week") << "Rapport toutes les semaines" << fr << "Rapport" << today << weekly;
    QTest::newRow("fr monday") << "Poubelles chaque lundi" << fr << "Poubelles" << monday << weekly;
    QTest::newRow("fr mondays") << "Poubelles tous les lundis" << fr << "Poubelles" << monday << weekly;
    QTest::newRow("fr month") << "Loyer chaque mois" << fr << "Loyer" << today << monthly;
    QTest::newRow("fr year") << "Impôts chaque année" << fr << "Impôts" << today << yearly;
    QTest::newRow("ja day") << "水やり 毎日" << ja << "水やり" << today << daily;
    QTest::newRow("ja monday") << "ごみ 毎週月曜日" << ja << "ごみ" << monday << weekly;
    QTest::newRow("ja month") << "家賃 毎月" << ja << "家賃" << today << monthly;
    QTest::newRow("zh week") << "报告 每周" << zh << "报告" << today << weekly;
    QTest::newRow("zh monday") << "垃圾 每周一" << zh << "垃圾" << monday << weekly;
    QTest::newRow("zh sunday") << "电话 每星期天" << zh << "电话" << QDate(2026, 12, 27) << weekly;
    // Numbers and words that say nothing about the rule.
    QTest::newRow("en number") << "Learn 20 words every day" << us << "Learn 20 words" << today << daily;
    QTest::newRow("en amount") << "Save 50 € every month" << us << "Save 50 €" << today << monthly;
    QTest::newRow("en unit") << "Plan the week every Sunday" << us << "Plan the week" << QDate(2026, 12, 27) << weekly;
    QTest::newRow("de all") << "Alle Pflanzen gießen jeden Montag" << de << "Alle Pflanzen gießen" << monday << weekly;
    QTest::newRow("zh year") << "报税 每年" << zh << "报税" << today << yearly;
}

void QuickRepeatTest::rules()
{
    QFETCH(QString, text);
    QFETCH(QString, locale);
    QFETCH(QString, rule);
    const TaskLogic::QuickAdd parsed = parse(text, locale);
    QTEST(parsed.summary, "title");

    // As TaskController::createQuickTask does.
    KCalendarCore::Todo::Ptr todo(new KCalendarCore::Todo);
    if (parsed.hasDue) {
        todo->setDtDue(parsed.due);
        todo->setAllDay(parsed.allDay);
    }
    TaskCalendar::startSeries(todo, parsed.recurrence, QDate(2026, 12, 22));

    QTEST(todo->dtDue().date(), "due");
    QCOMPARE(todo->dtStart().date(), todo->dtDue().date());
    QVERIFY(todo->allDay());
    KCalendarCore::ICalFormat format;
    const QString written = format.toICalString(todo);
    QVERIFY2(written.contains(rule + QStringLiteral("\r\n")), qPrintable(written));

    // The editor's "Repeat" shows it.
    QCOMPARE(TaskCalendar::recurrencePresetFromTodo(todo), parsed.recurrence);
}

// No rule: the text stays as typed, and no single task takes a guessed day.
void QuickRepeatTest::titles_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("locale");

    const QString de = QStringLiteral("de_DE");
    const QString us = QStringLiteral("en_US");
    const QString es = QStringLiteral("es_ES");
    const QString fr = QStringLiteral("fr_FR");
    const QString ja = QStringLiteral("ja_JP");
    const QString zh = QStringLiteral("zh_CN");
    QTest::newRow("de no time") << "Jeden Kunden anrufen" << de;
    QTest::newRow("en no time") << "Check every door" << us;
    QTest::newRow("de every morning") << "Jeden Morgen joggen" << de;
    QTest::newRow("de every second") << "Müll jeden zweiten Montag" << de;
    QTest::newRow("en other") << "Bins every other Monday" << us;
    QTest::newRow("en two weeks") << "Bins every 2 weeks 18:00" << us;
    QTest::newRow("en weekday") << "Stand-up every weekday 9:30" << us;
    QTest::newRow("de two days") << "Sport jeden Montag und Donnerstag" << de;
    QTest::newRow("de two days by comma") << "Sport jeden Montag, Donnerstag" << de;
    QTest::newRow("de until") << "Kurs jeden Montag bis 25.1." << de;
    QTest::newRow("en for a while") << "Pills every day for 2 weeks" << us;
    QTest::newRow("de day of the month") << "Miete jeden Monat am 15." << de;
    QTest::newRow("en day of the month") << "Rent every month on the 15th" << us;
    QTest::newRow("de other date") << "Müll jeden Montag 24.12." << de;
    QTest::newRow("de idea") << "Idee für jeden Tag" << de;
    QTest::newRow("en two rules") << "Gym every Monday every month" << us;
    QTest::newRow("en adverb") << "Daily report" << us;

    // The limit may stand before the rule.
    QTest::newRow("de day before") << "Miete am 15. jeden Monat" << de;
    QTest::newRow("en day before") << "Rent on the 15th every month" << us;
    QTest::newRow("fr day before") << "Loyer le 15 chaque mois" << fr;
    QTest::newRow("es day before") << "Alquiler el 15 cada mes" << es;
    QTest::newRow("de bare day") << "Miete jeden Monat 15." << de;
    QTest::newRow("de days before") << "Sport Montag und Donnerstag jede Woche" << de;
    QTest::newRow("en days") << "Gym every week on Monday and Thursday" << us;
    QTest::newRow("en span of days") << "Pills every day Monday to Friday" << us;
    QTest::newRow("en weekday of the month") << "Report every month on the first Friday" << us;
    QTest::newRow("de until before") << "Kurs bis 25.1. jeden Montag" << de;
    QTest::newRow("de month") << "TÜV jedes Jahr im März" << de;
    QTest::newRow("en end of the month") << "Report every month at the end" << us;

    QTest::newRow("en for a week") << "Pills every day for a week" << us;
    QTest::newRow("en this week") << "Pills every day this week" << us;
    QTest::newRow("de one week") << "Tabletten jeden Tag für eine Woche" << de;
    QTest::newRow("de weeks long") << "Tabletten jeden Tag 2 Wochen lang" << de;
    QTest::newRow("de weeks long before") << "2 Wochen lang jeden Tag Tabletten" << de;

    QTest::newRow("de every 2 weeks") << "Müll alle 2 Wochen Montag" << de;
    QTest::newRow("de every 2 weeks with time") << "Alle 2 Wochen Müll 18:00" << de;
    QTest::newRow("en every five weeks") << "Bins every five weeks Monday" << us;
    QTest::newRow("en morning") << "Bins every Monday morning" << us;

    QTest::newRow("ja day") << "家賃 毎月 15日" << ja;
    QTest::newRow("zh day") << "房租 每月 15号" << zh;
    QTest::newRow("ja days") << "ごみ 毎週月曜日 と 木曜日" << ja;
    QTest::newRow("zh days") << "垃圾 每周一 和 周四" << zh;
    QTest::newRow("zh until") << "垃圾 每周一 直到 1月25日" << zh;
    QTest::newRow("ja until") << "薬 毎日 1月25日まで" << ja;
    QTest::newRow("ja for weeks") << "薬 毎日 2週間" << ja;
    QTest::newRow("other language") << "Müll jeden Montag" << us;
}

void QuickRepeatTest::titles()
{
    QFETCH(QString, text);
    QFETCH(QString, locale);
    const TaskLogic::QuickAdd parsed = parse(text, locale);

    QCOMPARE(parsed.summary, text);
    QCOMPARE(parsed.recurrence, QString());
    QVERIFY(!parsed.hasDue);
    QVERIFY(parsed.spans.isEmpty());
}

void QuickRepeatTest::passedTimeStartsNextWeek()
{
    const QString text = QStringLiteral("Müll jeden Dienstag 8:00");
    const QString de = QStringLiteral("de_DE");
    QCOMPARE(parse(text, de, QTime(7, 0)).due, QDateTime(QDate(2026, 12, 22), QTime(8, 0)));
    QCOMPARE(parse(text, de, QTime(9, 0)).due, QDateTime(QDate(2026, 12, 29), QTime(8, 0)));
}

void QuickRepeatTest::labelsAndPriorityStillCount()
{
    const TaskLogic::QuickAdd parsed = parse(QStringLiteral("Müll jeden Montag 18 Uhr !hoch #haus"), QStringLiteral("de_DE"));
    QCOMPARE(parsed.summary, QStringLiteral("Müll"));
    QCOMPARE(parsed.recurrence, QStringLiteral("weekly"));
    QCOMPARE(parsed.due, QDateTime(QDate(2026, 12, 28), QTime(18, 0)));
    QCOMPARE(parsed.priority, 1);
    QCOMPARE(parsed.labels, QStringList{QStringLiteral("haus")});
}

void QuickRepeatTest::spanCoversThePhrase()
{
    const TaskLogic::QuickAdd parsed = parse(QStringLiteral("Müll jeden Montag"), QStringLiteral("de_DE"));
    QCOMPARE(parsed.spans.size(), 1);
    QCOMPARE(parsed.spans.first().start, 5);
    QCOMPARE(parsed.spans.first().length, 12);
    QCOMPARE(parsed.spans.first().kind, QStringLiteral("recurrence"));
}

// A suggestion takes Enter: "toutes les semaines" must be saved, not become "semaine prochaine".
void QuickRepeatTest::noSuggestionInTheRule()
{
    TaskLogic::QuickAddContext context;
    context.uiLanguage = QStringLiteral("fr_FR");
    const QString text = QStringLiteral("Rapport toutes les semaines");
    QCOMPARE(TaskLogic::suggestQuickAdd(text, text.size(), context).items.size(), 0);
}

QTEST_GUILESS_MAIN(QuickRepeatTest)
#include "quickrepeat_test.moc"
