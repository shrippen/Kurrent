#include "tasklogic.h"

#include <QTest>

// Quick entry: what a line of text becomes. Dates and their limits; the date words, labels,
// projects and priorities are in tasklogic_test.cpp.
class QuickAddTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void writtenDates_data();
    void writtenDates();
    void noDates_data();
    void noDates();
    void dateKeepsTheTime();
    void spanCoversTheWholeDate();
    void systemDateFormatDecides_data();
    void systemDateFormatDecides();
    void noSuggestionInsideADate();

private:
    static TaskLogic::QuickAdd parse(const QString &text, const QString &locale, const QDate &today)
    {
        TaskLogic::QuickAddContext context;
        context.uiLanguage = locale;
        return TaskLogic::parseQuickAdd(text, today, QTime(9, 0), context);
    }
};

void QuickAddTest::writtenDates_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("locale");
    QTest::addColumn<QDate>("today");
    QTest::addColumn<QDate>("due");
    QTest::addColumn<QString>("title");

    const QString de = QStringLiteral("de_DE");
    const QString us = QStringLiteral("en_US");
    const QString gb = QStringLiteral("en_GB");
    const QDate today(2026, 12, 22); // a Tuesday

    QTest::newRow("de day and month") << "Baum holen 24.12." << de << today << QDate(2026, 12, 24) << "Baum holen";
    QTest::newRow("de today") << "Baum holen 22.12." << de << today << today << "Baum holen";
    QTest::newRow("de next year") << "Steuer 3.1. machen" << de << today << QDate(2027, 1, 3) << "Steuer machen";
    QTest::newRow("de yesterday means next year") << "Feier 21.12." << de << today << QDate(2027, 12, 21) << "Feier";
    QTest::newRow("de with year") << "TÜV 03.04.2028" << de << today << QDate(2028, 4, 3) << "TÜV";
    QTest::newRow("de short year") << "TÜV 3.4.27" << de << today << QDate(2027, 4, 3) << "TÜV";
    QTest::newRow("de comma") << "24.12., Baum holen" << de << today << QDate(2026, 12, 24) << "Baum holen";
    QTest::newRow("de 3.4. is April") << "Impfung 3.4." << de << today << QDate(2027, 4, 3) << "Impfung";
    QTest::newRow("de leap day") << "Geburtstag 29.02." << de << today << QDate(2028, 2, 29) << "Geburtstag";
    QTest::newRow("de leap day in a leap year") << "Geburtstag 29.02." << de << QDate(2028, 2, 1) << QDate(2028, 2, 29) << "Geburtstag";
    QTest::newRow("de weekday fits") << "Essen Donnerstag 24.12." << de << today << QDate(2026, 12, 24) << "Essen";
    QTest::newRow("de short weekday fits") << "Essen Do., 24.12." << de << today << QDate(2026, 12, 24) << "Essen";
    QTest::newRow("de other weekday stays") << "Essen Montag 24.12." << de << today << QDate(2026, 12, 24) << "Essen Montag";
    QTest::newRow("de date beats word") << "morgen anrufen 24.12." << de << today << QDate(2026, 12, 24) << "morgen anrufen";
    QTest::newRow("de first date counts") << "Urlaub 24.12. bis 27.12." << de << today << QDate(2026, 12, 24) << "Urlaub bis 27.12.";

    QTest::newRow("de version before a deadline") << "Kernel 6.2 bis 27.12." << de << today << QDate(2026, 12, 27) << "Kernel 6.2 bis";
    QTest::newRow("de long version before a deadline") << "Update auf 5.27.11 bis 27.12." << de << today << QDate(2026, 12, 27) << "Update auf 5.27.11 bis";
    QTest::newRow("de version like a date") << "Kernel 6.6.30 bis 27.12." << de << today << QDate(2026, 12, 27) << "Kernel 6.6.30 bis";
    QTest::newRow("de version like a past date") << "Update auf 5.10.11 bis 27.12." << de << today << QDate(2026, 12, 27) << "Update auf 5.10.11 bis";
    QTest::newRow("de version like a day of this month") << "Kernel 6.12.26 bis 27.12." << de << today << QDate(2026, 12, 27) << "Kernel 6.12.26 bis";
    QTest::newRow("de pages before a deadline") << "Seiten 10-20 bis 27.12." << de << today << QDate(2026, 12, 27) << "Seiten 10-20 bis";
    QTest::newRow("de years before a deadline") << "Budget 2026/27 bis 24.12." << de << today << QDate(2026, 12, 24) << "Budget 2026/27 bis";
    QTest::newRow("de ordinal before a deadline") << "Mahnung 3. bis 27.12." << de << today << QDate(2026, 12, 27) << "Mahnung 3. bis";

    QTest::newRow("us 12/11 is December") << "Call 12/11" << us << QDate(2026, 8, 13) << QDate(2026, 12, 11) << "Call";
    QTest::newRow("gb 12/11 is November") << "Call 12/11" << gb << QDate(2026, 8, 13) << QDate(2026, 11, 12) << "Call";
    QTest::newRow("us with year") << "Call 1/5/2027" << us << today << QDate(2027, 1, 5) << "Call";
    QTest::newRow("us short year") << "Call 1/5/27" << us << today << QDate(2027, 1, 5) << "Call";
    QTest::newRow("us 01/02 is a date") << "Call 01/02" << us << today << QDate(2027, 1, 2) << "Call";
    QTest::newRow("us weekday fits") << "Call Thu 12/24" << us << today << QDate(2026, 12, 24) << "Call";
    QTest::newRow("es day first") << "Pagar 5/1" << "es_ES" << today << QDate(2027, 1, 5) << "Pagar";
    QTest::newRow("fr day first") << "Payer 24/12" << "fr_FR" << today << QDate(2026, 12, 24) << "Payer";
    QTest::newRow("ja") << "支払い 12月24日" << "ja_JP" << today << QDate(2026, 12, 24) << "支払い";
    QTest::newRow("zh with year") << "付款 2027年1月5日" << "zh_CN" << today << QDate(2027, 1, 5) << "付款";
    QTest::newRow("iso everywhere") << "Call 2027-01-05" << de << today << QDate(2027, 1, 5) << "Call";
    QTest::newRow("dotted with year everywhere") << "Call 24.12.2026" << us << today << QDate(2026, 12, 24) << "Call";

    QTest::newRow("de in days") << "Müll in 3 Tagen raus" << de << today << QDate(2026, 12, 25) << "Müll raus";
    QTest::newRow("de in one day") << "Müll in einem Tag" << de << today << QDate(2026, 12, 23) << "Müll";
    QTest::newRow("de in weeks") << "Anruf in 2 Wochen" << de << today << QDate(2027, 1, 5) << "Anruf";
    QTest::newRow("de in a month") << "Anruf in 1 Monat" << de << QDate(2027, 1, 31) << QDate(2027, 2, 28) << "Anruf";
    QTest::newRow("en in days") << "Call in 3 days" << us << today << QDate(2026, 12, 25) << "Call";
    QTest::newRow("en in a week") << "Call in a week" << us << today << QDate(2026, 12, 29) << "Call";
    QTest::newRow("en spoken in de") << "Call in 3 days" << de << today << QDate(2026, 12, 25) << "Call";
    QTest::newRow("es in days") << "Llamar en 3 días" << "es_ES" << today << QDate(2026, 12, 25) << "Llamar";
    QTest::newRow("fr in months") << "Appeler dans 2 mois" << "fr_FR" << today << QDate(2027, 2, 22) << "Appeler";
    QTest::newRow("ja in weeks") << "電話 2週間後" << "ja_JP" << today << QDate(2027, 1, 5) << "電話";
    QTest::newRow("ja in a month") << "電話 1か月後" << "ja_JP" << today << QDate(2027, 1, 22) << "電話";
    QTest::newRow("zh in days") << "打电话 3天后" << "zh_CN" << today << QDate(2026, 12, 25) << "打电话";
}

void QuickAddTest::writtenDates()
{
    QFETCH(QString, text);
    QFETCH(QString, locale);
    QFETCH(QDate, today);
    const TaskLogic::QuickAdd parsed = parse(text, locale, today);

    QTEST(parsed.due.date(), "due");
    QTEST(parsed.summary, "title");
    QVERIFY(parsed.hasDue);
    QVERIFY(parsed.hasDate);
    QVERIFY(parsed.allDay);
}

// What only looks like a date stays in the title, and the task gets no due date.
void QuickAddTest::noDates_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("locale");

    const QString de = QStringLiteral("de_DE");
    const QString us = QStringLiteral("en_US");
    const QString gb = QStringLiteral("en_GB");
    QTest::newRow("version") << "Version 2.1 testen" << de;
    QTest::newRow("version at the end of a sentence") << "Fehler in Version 2.1." << de;
    QTest::newRow("version of three numbers") << "Update auf 5.27.11" << de;
    QTest::newRow("version like a far date") << "Kernel 6.6.30 bauen" << de;
    QTest::newRow("chapter") << "Kapitel 3.4. lesen" << de;
    QTest::newRow("decimal") << "3.4 Liter Milch" << de;
    QTest::newRow("no such day") << "Test 31.02." << de;
    QTest::newRow("no leap year") << "Test 29.02.2027" << de;
    QTest::newRow("past year") << "Rechnung 24.12.2025 ablegen" << de;
    QTest::newRow("past day of this year") << "Rechnung 1.12.2026 ablegen" << de;
    QTest::newRow("the task is about that day") << "Protokoll vom 3.4. lesen" << de;
    QTest::newRow("since a weekday") << "Fehler seit Donnerstag, 24.12." << de;
    QTest::newRow("slash in German") << "Seiten 12/11" << de;
    QTest::newRow("dots in English") << "Read 3.4. again" << us;
    QTest::newRow("round the clock us") << "Set up 24/7 support" << us;
    QTest::newRow("round the clock gb") << "Set up 24/7 support" << gb;
    QTest::newRow("a half") << "Buy 1/2 pound of tea" << us;
    QTest::newRow("part of") << "Read part 5/12" << us;
    QTest::newRow("no such month") << "Ratio 13/14" << us;
    QTest::newRow("in without unit") << "Check in 3 rooms" << us;
    QTest::newRow("four digits") << "Anruf in 0000 Tagen" << de;
    QTest::newRow("de from day to day") << "Urlaub vom 24.12. bis 27.12." << de;
    QTest::newRow("us from day to day") << "Leave from 12/24 to 12/27" << us;
    QTest::newRow("de from day up to the day") << "Urlaub vom 24.12. bis zum 27.12." << de;
    QTest::newRow("de from bare day") << "Urlaub vom 24. bis 27.12." << de;
    QTest::newRow("de from a past day") << "Abrechnung vom 1.12.2026 bis 31.12.2026" << de;
    QTest::newRow("us from a past day") << "Report from 12/1/2026 to 12/31/2026" << us;
    QTest::newRow("us through") << "Leave from 12/24 through 12/27" << us;
    QTest::newRow("phone number") << "Anruf 030/1234567" << de;
}

void QuickAddTest::noDates()
{
    QFETCH(QString, text);
    QFETCH(QString, locale);
    const TaskLogic::QuickAdd parsed = parse(text, locale, QDate(2026, 12, 22));

    // "since Thursday": the day's name alone is a date word as before, the number is not.
    if (QString::fromLatin1(QTest::currentDataTag()) == QLatin1String("since a weekday")) {
        QVERIFY(parsed.summary.contains(QStringLiteral("24.12.")));
        return;
    }
    QVERIFY(!parsed.hasDue);
    QCOMPARE(parsed.summary, text);
}

void QuickAddTest::dateKeepsTheTime()
{
    const TaskLogic::QuickAdd parsed =
        parse(QStringLiteral("Zahnarzt 3.1. 8:30 !hoch #gesundheit"), QStringLiteral("de_DE"), QDate(2026, 12, 22));
    QCOMPARE(parsed.summary, QStringLiteral("Zahnarzt"));
    QCOMPARE(parsed.due, QDateTime(QDate(2027, 1, 3), QTime(8, 30)));
    QVERIFY(!parsed.allDay);
    QCOMPARE(parsed.priority, 1);
    QCOMPARE(parsed.labels, QStringList{QStringLiteral("gesundheit")});
}

// The entry field paints the spans: "in 3 Tagen" is one, with the day it means.
void QuickAddTest::spanCoversTheWholeDate()
{
    const TaskLogic::QuickAdd parsed =
        parse(QStringLiteral("Müll in 3 Tagen"), QStringLiteral("de_DE"), QDate(2026, 12, 22));
    QCOMPARE(parsed.spans.size(), 1);
    QCOMPARE(parsed.spans.first().start, 5);
    QCOMPARE(parsed.spans.first().length, 10);
    QCOMPARE(parsed.spans.first().kind, QStringLiteral("date"));
    QCOMPARE(parsed.spans.first().value, QStringLiteral("2026-12-25"));
}

// Plasma sets the date format apart from the language: "5/4" is read as the system writes dates.
void QuickAddTest::systemDateFormatDecides_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("locale");
    QTest::addColumn<QString>("format");
    QTest::addColumn<QDate>("due");

    const QString us = QStringLiteral("en_US");
    const QString de = QStringLiteral("de_DE");
    QTest::newRow("us in English") << "Dentist 5/4" << us << "M/d/yy" << QDate(2027, 5, 4);
    QTest::newRow("gb in English") << "Dentist 5/4" << us << "dd/MM/yyyy" << QDate(2027, 4, 5);
    QTest::newRow("de in English") << "Dentist 24.12." << us << "dd.MM.yy" << QDate(2026, 12, 24);
    QTest::newRow("ISO keeps the language, de") << "Zahnarzt 24.12." << de << "yyyy-MM-dd" << QDate(2026, 12, 24);
    QTest::newRow("ISO keeps the language, us") << "Dentist 12/24" << us << "yyyy-MM-dd" << QDate(2026, 12, 24);
}

void QuickAddTest::systemDateFormatDecides()
{
    QFETCH(QString, text);
    QFETCH(QString, locale);
    QFETCH(QString, format);
    TaskLogic::QuickAddContext context;
    context.uiLanguage = locale;
    context.shortDate = format;
    QTEST(TaskLogic::parseQuickAdd(text, QDate(2026, 12, 22), QTime(9, 0), context).due.date(), "due");
}

// A suggestion takes Enter: "dans une semaine" became "dans une semaine prochaine" instead of
// being saved.
void QuickAddTest::noSuggestionInsideADate()
{
    TaskLogic::QuickAddContext context;
    context.uiLanguage = QStringLiteral("fr_FR");
    const QString text = QStringLiteral("Appeler dans une semaine");
    QCOMPARE(TaskLogic::suggestQuickAdd(text, text.size(), context).items.size(), 0);
    const QString open = QStringLiteral("Appeler semaine");
    QVERIFY(!TaskLogic::suggestQuickAdd(open, open.size(), context).items.isEmpty());
}

QTEST_GUILESS_MAIN(QuickAddTest)
#include "quickadd_test.moc"
