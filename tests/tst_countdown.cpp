#include <QtTest>

#include "Countdown.h"
#include "Fixtures.h"

using namespace islamic;

class CountdownTest : public QObject {
    Q_OBJECT
private:
    static Day day(const QDate &date)
    {
        return test::makeDay(date, 1448, 6, 20,
                             QTime(5, 0), QTime(6, 30), QTime(12, 30),
                             QTime(15, 45), QTime(18, 20), QTime(19, 45));
    }
    static QDateTime at(const QDate &date, int h, int m)
    {
        return QDateTime(date, QTime(h, m), Qt::UTC);
    }

private slots:
    void beforeFajrPointsAtFajr()
    {
        const QDate today(2026, 12, 24);                 // Thursday
        const Day d = day(today);
        const NextPrayer next = nextPrayer(d, nullptr, at(today, 4, 0));
        QCOMPARE(next.state, NextState::WaitingAdhan);
        QCOMPARE(next.key, PrayerKey::Fajr);
        QCOMPARE(next.seconds, 3600);
        QVERIFY(!next.jumua);
    }

    void insideTheWindowItIsInPrayer()
    {
        const QDate today(2026, 12, 24);
        const Day d = day(today);
        const NextPrayer next = nextPrayer(d, nullptr, at(today, 5, 5));
        QCOMPARE(next.state, NextState::InPrayer);
        QCOMPARE(next.key, PrayerKey::Fajr);
        QCOMPARE(next.seconds, 300);
    }

    void windowClosesAndTheNextPrayerTakesOver()
    {
        const QDate today(2026, 12, 24);
        const Day d = day(today);
        const NextPrayer next = nextPrayer(d, nullptr, at(today, 5, 25));
        QCOMPARE(next.state, NextState::WaitingAdhan);
        QCOMPARE(next.key, PrayerKey::Dhuhr);
        QCOMPARE(next.seconds, (7 * 3600 + 5 * 60));
    }

    void afterIshaItPointsAtTomorrowsFajr()
    {
        const QDate today(2026, 12, 24);
        const Day tomorrow = day(today.addDays(1));
        const NextPrayer next = nextPrayer(day(today), &tomorrow, at(today, 20, 30));
        QCOMPARE(next.state, NextState::WaitingAdhan);
        QCOMPARE(next.key, PrayerKey::Fajr);
        QCOMPARE(next.seconds, 8 * 3600 + 30 * 60);
        QCOMPARE(next.target, at(today.addDays(1), 5, 0));
    }

    void withoutTomorrowItIsIdle()
    {
        const QDate today(2026, 12, 24);
        const NextPrayer next = nextPrayer(day(today), nullptr, at(today, 20, 30));
        QCOMPARE(next.state, NextState::Idle);
        QCOMPARE(next.seconds, 0);
    }

    void fridayDhuhrIsJumua()
    {
        const QDate friday(2026, 12, 25);                // Friday
        const NextPrayer next = nextPrayer(day(friday), nullptr, at(friday, 10, 0));
        QCOMPARE(next.key, PrayerKey::Dhuhr);
        QVERIFY(next.jumua);
        const QDate thursday(2026, 12, 24);
        const NextPrayer other = nextPrayer(day(thursday), nullptr, at(thursday, 10, 0));
        QVERIFY(!other.jumua);
    }

    void rowStates()
    {
        const QDate today(2026, 12, 24);
        const Day d = day(today);
        const QDateTime now = at(today, 5, 5);
        QCOMPARE(rowState(d, PrayerKey::Fajr, now), QStringLiteral("inPrayer"));
        QCOMPARE(rowState(d, PrayerKey::Sunrise, now), QStringLiteral("later"));
        QCOMPARE(rowState(d, PrayerKey::Dhuhr, now), QStringLiteral("later"));
        QCOMPARE(rowState(d, PrayerKey::Sunrise, at(today, 7, 0)), QStringLiteral("passed"));
        QCOMPARE(rowState(d, PrayerKey::Isha, at(today, 21, 0)), QStringLiteral("passed"));
    }

    void missingRowIsAbsent()
    {
        Day d = day(QDate(2026, 12, 24));
        d.prayers.at(static_cast<int>(PrayerKey::Isha)).local = QTime();
        d.prayers.at(static_cast<int>(PrayerKey::Isha)).utc = QDateTime();
        QCOMPARE(rowState(d, PrayerKey::Isha, at(QDate(2026, 12, 24), 20, 0)), QStringLiteral("absent"));
        const NextPrayer next = nextPrayer(d, nullptr, at(QDate(2026, 12, 24), 18, 30));
        QCOMPARE(next.key, PrayerKey::Maghrib);   // the absent Isha is skipped
        QCOMPARE(next.state, NextState::InPrayer);
        QCOMPARE(next.seconds, 600);
    }
};

QTEST_MAIN(CountdownTest)
#include "tst_countdown.moc"
