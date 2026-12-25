#include <QtTest>

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "Fixtures.h"
#include "Hijri.h"

using namespace islamic;

// The Umm al-Qura calendar in code: every day the provider dated is compared,
// the table's two edges are checked, and every day of the table's 56 000 days
// round-trips.
class HijriTest : public QObject {
    Q_OBJECT
private slots:
    void knownDates()
    {
        check(QDate(2026, 1, 1), 1447, 7, 12);
        check(QDate(2026, 12, 25), 1448, 7, 16);
        check(QDate(2027, 2, 8), 1448, 9, 1);
        check(QDate(1945, 12, 5), 1365, 1, 1);
        check(QDate(1979, 11, 20), 1400, 1, 1);
        check(QDate(2077, 11, 16), 1500, 12, 30);
    }

    // The provider's per-day Hijri date, for every day of every payload.
    void matchesEveryPayloadDay()
    {
        QDir dir(QStringLiteral(FIXTURES_DIR));
        const QStringList files = dir.entryList({ QStringLiteral("year_*.json"), QStringLiteral("month_*.json") },
                                                 QDir::Files, QDir::Name);
        QVERIFY(files.size() >= 12);
        int days = 0;
        for (const QString &name : files) {
            const QJsonObject root = QJsonDocument::fromJson(test::fixture(name)).object();
            for (const QJsonValue &value : root.value(QStringLiteral("days")).toArray()) {
                const QJsonObject day = value.toObject();
                const QDate date = QDate::fromString(day.value(QStringLiteral("date")).toString(), Qt::ISODate);
                const QStringList parts = day.value(QStringLiteral("hijri")).toString().split(QLatin1Char('-'));
                QCOMPARE(parts.size(), 3);
                const HijriDate got = hijriForDate(date);
                QCOMPARE(got.year, parts.at(0).toInt());
                QCOMPARE(got.month, parts.at(1).toInt());
                QCOMPARE(got.day, parts.at(2).toInt());
                QCOMPARE(dateForHijri(got), date);
                ++days;
            }
        }
        qInfo("checked %d dated days of the payloads", days);
        QVERIFY(days > 2500);
    }

    // The edges of the table: inside is a date, outside is invalid.
    void tableEdges()
    {
        QVERIFY(hijriForDate(QDate(1945, 12, 5)).isValid());
        QVERIFY(!hijriForDate(QDate(1945, 12, 4)).isValid());
        QVERIFY(!hijriForDate(QDate(1900, 1, 1)).isValid());
        QVERIFY(hijriForDate(QDate(2077, 11, 16)).isValid());
        QVERIFY(!hijriForDate(QDate(2077, 11, 17)).isValid());
        QVERIFY(!hijriForDate(QDate()).isValid());

        QVERIFY(dateForHijri({ 1365, 1, 1 }).isValid());
        QVERIFY(!dateForHijri({ 1364, 12, 29 }).isValid());
        QVERIFY(!dateForHijri({ 1501, 1, 1 }).isValid());
        QVERIFY(dateForHijri({ 1500, 12, 30 }).isValid());
        QVERIFY(!dateForHijri({ 1500, 12, 31 }).isValid());
    }

    void rejectsNonsense()
    {
        QVERIFY(!dateForHijri({}).isValid());
        QVERIFY(!dateForHijri({ 1448, 0, 1 }).isValid());
        QVERIFY(!dateForHijri({ 1448, 13, 1 }).isValid());
        QVERIFY(!dateForHijri({ 1448, 7, 0 }).isValid());
        QVERIFY(!dateForHijri({ 1448, 7, 31 }).isValid());
        QVERIFY(!dateForHijri({ 1448, 7, -1 }).isValid());
        // A 29-day month has no day 30.
        const QDate first = dateForHijri({ 1448, 7, 1 });
        QVERIFY(first.isValid());
        const int length = int(first.daysTo(dateForHijri({ 1448, 8, 1 })));
        QVERIFY(length == 29 || length == 30);
        QCOMPARE(dateForHijri({ 1448, 7, length }).isValid(), true);
        QCOMPARE(dateForHijri({ 1448, 7, length + 1 }).isValid(), false);
    }

    // Every day from the first of the table to the last: date -> Hijri ->
    // date, and the Hijri days advance by one.
    void roundTripsEveryDayOfTheTable()
    {
        const QDate first = dateForHijri({ 1365, 1, 1 });
        const QDate last = dateForHijri({ 1500, 12, 30 });
        QVERIFY(first.isValid());
        QVERIFY(last.isValid());
        QVERIFY(first < last);

        int count = 0;
        int previousMonthDays = 0;
        for (QDate date = first; date <= last; date = date.addDays(1)) {
            const HijriDate hijri = hijriForDate(date);
            QVERIFY2(hijri.isValid(), qPrintable(date.toString(Qt::ISODate)));
            QCOMPARE(dateForHijri(hijri), date);
            if (count == 0) {
                QCOMPARE(hijri.year, 1365);
                QCOMPARE(hijri.month, 1);
                QCOMPARE(hijri.day, 1);
            }
            if (hijri.day == 1) {
                if (previousMonthDays > 0)
                    QVERIFY(previousMonthDays == 29 || previousMonthDays == 30);
                previousMonthDays = 0;
            }
            ++previousMonthDays;
            ++count;
        }
        qInfo("round-tripped %d days", count);
        QVERIFY(count > 45000);
        QCOMPARE(previousMonthDays, 30);
    }

private:
    void check(const QDate &date, int y, int m, int d)
    {
        const HijriDate got = hijriForDate(date);
        QCOMPARE(got.year, y);
        QCOMPARE(got.month, m);
        QCOMPARE(got.day, d);
        QCOMPARE(dateForHijri(got), date);
        const HijriDate direct { y, m, d };
        QCOMPARE(dateForHijri(direct), date);
    }
};

QTEST_APPLESS_MAIN(HijriTest)
#include "tst_hijri.moc"
