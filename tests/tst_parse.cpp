#include <QtTest>

#include "Fixtures.h"
#include "Year.h"
#include "Countdown.h"

using namespace islamic;

class ParseTest : public QObject {
    Q_OBJECT
private slots:
    void parsesYearFile()
    {
        const Year year = parseYear(test::fixture(QStringLiteral("year_2027.json")), 2027);
        QVERIFY2(year.ok, qPrintable(year.error));
        QCOMPARE(year.days.size(), 365);
        QCOMPARE(year.timeZone, QStringLiteral("Africa/Tunis"));
        QCOMPARE(year.country, QStringLiteral("TN"));
        QCOMPARE(year.method.id, QStringLiteral("tn_ministry"));
        QCOMPARE(year.method.asr, QStringLiteral("standard"));
        QCOMPARE(year.attributionText, QStringLiteral("Prayer times by Iqamah"));
        QCOMPARE(year.attributionUrl, QStringLiteral("https://iqamah.org"));

        const Day &first = year.days.first();
        QCOMPARE(first.date, QDate(2027, 1, 1));
        QCOMPARE(first.hijri.year, 1448);
        QCOMPARE(first.hijri.month, 7);
        QCOMPARE(first.hijri.day, 23);
        QCOMPARE(first.prayer(PrayerKey::Fajr).local, QTime(6, 1));
        QCOMPARE(first.prayer(PrayerKey::Sunrise).local, QTime(7, 31));
        QCOMPARE(first.prayer(PrayerKey::Dhuhr).local, QTime(12, 34));
        QCOMPARE(first.prayer(PrayerKey::Asr).local, QTime(15, 5));
        QCOMPARE(first.prayer(PrayerKey::Maghrib).local, QTime(17, 26));
        QCOMPARE(first.prayer(PrayerKey::Isha).local, QTime(18, 53));
        QCOMPARE(first.prayer(PrayerKey::Fajr).utc, QDateTime(QDate(2027, 1, 1), QTime(5, 1), Qt::UTC));

        // Every day of a healthy year sits on its own date.
        for (const Day &day : year.days) {
            QCOMPARE(day.prayer(PrayerKey::Dhuhr).dayOffset, 0);
            QVERIFY(day.hijri.isValid());
        }
    }

    void rejectsWhatItCannotUse()
    {
        QVERIFY(!parseYear(QByteArray("not json"), 2027).ok);
        QVERIFY(!parseYear(QByteArray("{}"), 2027).ok);
        QVERIFY(!parseYear(QByteArray("{\"days\":[]}"), 2027).ok);
        QVERIFY(!parseYear(QByteArray("{\"days\":[{\"date\":\"nope\"}]}"), 2027).ok);
    }

    void toleratesAMissingRow()
    {
        const QByteArray json = R"({"days":[{"date":"2027-01-01","hijri":"1448-07-23",
            "fajr":null,"sunrise":"07:31","dhuhr":"12:34","asr":"15:05",
            "maghrib":"17:26","isha":"18:53"}]})";
        const Year year = parseYear(json, 2027);
        QVERIFY(year.ok);
        QCOMPARE(year.days.size(), 1);
        QVERIFY(!year.days.first().prayer(PrayerKey::Fajr).isValid());
        QCOMPARE(year.days.first().prayer(PrayerKey::Sunrise).local, QTime(7, 31));
    }

    void readsAPolarDayWithMissingRows()
    {
        const Year year = parseYear(test::fixture(QStringLiteral("year_tromso_polar.json")), 2027);
        QVERIFY2(year.ok, qPrintable(year.error));
        QCOMPARE(year.days.size(), 2);
        const Day *june = dayFor(year.days, QDate(2027, 6, 21));
        QVERIFY(june);
        QVERIFY(!june->prayer(PrayerKey::Fajr).isValid());
        QCOMPARE(june->prayer(PrayerKey::Dhuhr).local, QTime(12, 47));
        QCOMPARE(june->prayer(PrayerKey::Dhuhr).utc, QDateTime(QDate(2027, 6, 21), QTime(10, 47), Qt::UTC));
        const Day *december = dayFor(year.days, QDate(2027, 12, 21));
        QVERIFY(december);
        QCOMPARE(december->prayer(PrayerKey::Fajr).local, QTime(6, 28));
        QVERIFY(!december->prayer(PrayerKey::Sunrise).isValid());
        QCOMPARE(rowState(*december, PrayerKey::Sunrise, QDateTime(QDate(2027, 12, 21), QTime(10, 0), Qt::UTC)),
                 QStringLiteral("absent"));
    }

    void acceptsAnglesAndMinutesInMethod()
    {
        const QByteArray json = R"({"days":[{"date":"2027-01-01","hijri":"1448-07-23",
            "fajr":"05:01","sunrise":"07:31","dhuhr":"12:34","asr":"15:05",
            "maghrib":"17:26","isha":"18:53"}],
            "method":{"id":"x","fajr":"90 min","isha":17.5}})";
        const Year year = parseYear(json, 2027);
        QVERIFY(year.ok);
        QCOMPARE(year.method.fajrMinutes, 90);
        QCOMPARE(year.method.fajrAngle, -1.0);
        QCOMPARE(year.method.ishaAngle, 17.5);
    }
};

QTEST_MAIN(ParseTest)
#include "tst_parse.moc"
