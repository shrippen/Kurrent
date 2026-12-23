#include "digest.h"

#include <QTest>
#include <QTimeZone>

namespace {

constexpr int kEight = 8 * 60;
constexpr int kHalfPastTwo = 2 * 60 + 30;
constexpr int kScanSecs = 30;
constexpr int kDaySecs = 24 * 60 * 60;

const QDate kDay(2026, 12, 22);
const QDate kSpringForward(2026, 3, 29); // 02:00 -> 03:00
const QDate kFallBack(2026, 10, 25); // 03:00 -> 02:00

}

class DigestTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void decides_data();
    void decides();
    void oncePerDstDay_data();
    void oncePerDstDay();
};

void DigestTest::decides_data()
{
    QTest::addColumn<QTime>("time");
    QTest::addColumn<QDate>("lastDay");
    QTest::addColumn<bool>("sends");

    QTest::newRow("before the time") << QTime(7, 59) << kDay.addDays(-1) << false;
    QTest::newRow("at the time") << QTime(8, 0) << kDay.addDays(-1) << true;
    QTest::newRow("never sent") << QTime(8, 0) << QDate() << true;
    QTest::newRow("asleep at 08:00, opened at 10:30") << QTime(10, 30) << kDay.addDays(-1) << true;
    QTest::newRow("opened only at 20:00") << QTime(20, 0) << kDay.addDays(-3) << true;
    QTest::newRow("sent today") << QTime(10, 30) << kDay << false;
    QTest::newRow("clock set back a day") << QTime(10, 30) << kDay.addDays(1) << false;
    QTest::newRow("clock set back further") << QTime(10, 30) << kDay.addDays(30) << true;
}

void DigestTest::decides()
{
    QFETCH(QTime, time);
    QFETCH(QDate, lastDay);
    QFETCH(bool, sends);

    const Digest::Decision decision = Digest::decide(QDateTime(kDay, time), kEight, lastDay);

    QCOMPARE(decision == Digest::Decision::Send, sends);
}

void DigestTest::oncePerDstDay_data()
{
    QTest::addColumn<QDate>("day");
    QTest::addColumn<QTime>("sentAt");
    QTest::addColumn<int>("utcOffsetHours");

    // 02:30 does not exist: the first scan after the gap. It happens twice: the first one.
    QTest::newRow("spring forward") << kSpringForward << QTime(3, 0) << 2;
    QTest::newRow("fall back") << kFallBack << QTime(2, 30) << 2;
}

// Every 30 s scan of the whole day, as the reminders do it.
void DigestTest::oncePerDstDay()
{
    QFETCH(QDate, day);
    QFETCH(QTime, sentAt);
    QFETCH(int, utcOffsetHours);

    const QTimeZone berlin("Europe/Berlin");
    const QDateTime start = QDateTime(day, QTime(0, 0), berlin);
    QDate lastDay = day.addDays(-1);
    QList<QDateTime> sent;

    for (int secs = 0; secs < kDaySecs + 60 * 60; secs += kScanSecs) {
        const QDateTime now = start.toUTC().addSecs(secs).toTimeZone(berlin);
        if (now.date() != day || Digest::decide(now, kHalfPastTwo, lastDay) != Digest::Decision::Send) {
            continue;
        }
        sent.append(now);
        lastDay = now.date();
    }

    QCOMPARE(sent.size(), 1);
    QCOMPARE(sent.first().time(), sentAt);
    QCOMPARE(sent.first().offsetFromUtc(), utcOffsetHours * 60 * 60);
}

QTEST_GUILESS_MAIN(DigestTest)
#include "digest_test.moc"
