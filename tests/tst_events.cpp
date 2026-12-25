#include <QtTest>

#include "Events.h"
#include "Fixtures.h"

using namespace islamic;

class EventsTest : public QObject {
    Q_OBJECT
private:
    // 30 days of Ramadan 1448 followed by 10 days of Shawwal, on a made-up
    // Gregorian run starting 2027-01-01.
    static QVector<Day> span()
    {
        QVector<Day> days;
        for (int i = 0; i < 40; ++i) {
            const QDate date(2027, 1, 1);
            int hy = 1448, hm = 9, hd = i + 1;
            if (hd > 30) { hm = 10; hd -= 30; }
            days.append(test::makeDay(date.addDays(i), hy, hm, hd,
                                      QTime(5, 30), QTime(7, 10), QTime(12, 30),
                                      QTime(15, 40), QTime(18, 10), QTime(19, 35)));
        }
        return days;
    }

private slots:
    void tableHasTheNineDays()
    {
        QCOMPARE(eventDefs().size(), 9);
        QStringList ids;
        for (const EventDef &def : eventDefs())
            ids << def.id;
        QVERIFY(ids.contains(QStringLiteral("ramadan")));
        QVERIFY(ids.contains(QStringLiteral("fitr")));
        QVERIFY(ids.contains(QStringLiteral("arafah")));
        QVERIFY(ids.contains(QStringLiteral("adha")));
    }

    void findsCurrentAndNext()
    {
        const QVector<Day> days = span();
        const QDate today = QDate(2027, 1, 10);          // 9 Ramadan
        const EventsAround around = aroundEvents(today, days);
        QVERIFY(around.hasCurrent);
        QCOMPARE(around.currentId, QStringLiteral("ramadan"));
        QCOMPARE(around.currentDaysAgo, 9);
        QVERIFY(around.hasNext);
        QCOMPARE(around.nextId, QStringLiteral("lastten"));
        QCOMPARE(around.nextDaysAway, 11);
        QCOMPARE(around.nextDate, QDate(2027, 1, 21));
    }

    void onTheDayItBecomesCurrent()
    {
        const QVector<Day> days = span();
        const EventsAround around = aroundEvents(QDate(2027, 1, 1), days);
        QCOMPARE(around.currentId, QStringLiteral("ramadan"));
        QCOMPARE(around.currentDaysAgo, 0);
        QCOMPARE(around.nextId, QStringLiteral("lastten"));
    }

    void ramadanDaysCarryImsakAndIftar()
    {
        const QVector<Day> days = span();
        const QDate today = QDate(2027, 1, 6);           // 6 Ramadan
        const QDateTime now(QDate(2027, 1, 6), QTime(12, 0), Qt::UTC);
        const RamadanInfo info = ramadanInfo(today, days, now);
        QVERIFY(info.active);
        QCOMPARE(info.day, 6);
        QCOMPARE(info.imsak, QTime(5, 30));
        QCOMPARE(info.iftar, QTime(18, 10));
        QVERIFY(info.toIftar == 6 * 3600 + 10 * 60);
        QVERIFY(info.toImsak == 17 * 3600 + 30 * 60);
        QVERIFY(info.progress > 0.0 && info.progress < 1.0);
    }

    void beforeRamadanCountsTheDays()
    {
        const QVector<Day> days = span();
        const QDate today = QDate(2026, 12, 20);
        const Day todayDay = test::makeDay(today, 1448, 8, 11, QTime(5, 30), QTime(7, 10),
                                           QTime(12, 30), QTime(15, 40), QTime(18, 10), QTime(19, 35));
        QVector<Day> withToday;
        withToday.append(todayDay);
        withToday += days;
        const RamadanInfo info = ramadanInfo(today, withToday,
                                             QDateTime(QDate(2026, 12, 20), QTime(10, 0), Qt::UTC));
        QVERIFY(!info.active);
        QCOMPARE(info.daysToStart, 12);
        QCOMPARE(info.startDate, QDate(2027, 1, 1));
    }

    void jumuahIsTodayOnFridayOrCountsDown()
    {
        const QVector<Day> days = span();
        // 2027-01-01 is a Friday.
        const JumuahInfo today = jumuahInfo(QDate(2027, 1, 1), days,
                                            QDateTime(QDate(2027, 1, 1), QTime(11, 0), Qt::UTC));
        QVERIFY(today.isToday);
        QCOMPARE(today.daysAway, 0);
        QCOMPARE(today.time, QTime(12, 30));
        QVERIFY(today.seconds == 90 * 60);

        const JumuahInfo sunday = jumuahInfo(QDate(2027, 1, 3), days,
                                             QDateTime(QDate(2027, 1, 3), QTime(11, 0), Qt::UTC));
        QVERIFY(!sunday.isToday);
        QCOMPARE(sunday.daysAway, 5);
        QCOMPARE(sunday.time, QTime(12, 30));
    }
};

QTEST_MAIN(EventsTest)
#include "tst_events.moc"
