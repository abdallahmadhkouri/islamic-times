#include <QtTest>

#include "Fixtures.h"
#include "Map.h"

using namespace islamic;

class MapTest : public QObject {
    Q_OBJECT
private slots:
    void emptyDayGivesAnEmptyMap()
    {
        MapInput in;
        QVERIFY(buildDayMap(in, QDateTime::currentDateTimeUtc()).isEmpty());
    }

    void buildsTheShapeTheTilesRead()
    {
        const Year year = parseYear(test::fixture(QStringLiteral("year_2027.json")), 2027);
        QVERIFY2(year.ok, qPrintable(year.error));
        const Day *today = dayFor(year.days, QDate(2027, 2, 8));   // 1 Ramadan 1448
        QVERIFY(today);
        QCOMPARE(today->hijri.month, 9);
        QCOMPARE(today->hijri.day, 1);
        const Day *tomorrow = dayFor(year.days, QDate(2027, 2, 9));
        QVERIFY(tomorrow);

        MapInput in;
        in.today = *today;
        in.tomorrow = tomorrow;
        in.method = year.method.id;
        in.events = aroundEvents(today->date, year.days);
        const QDateTime now(QDate(2027, 2, 8), QTime(5, 20), Qt::UTC);
        in.ramadan = ramadanInfo(today->date, year.days, now);
        in.jumuah = jumuahInfo(today->date, year.days, now);

        const QVariantMap map = buildDayMap(in, now);
        QCOMPARE(map.value(QStringLiteral("date")).toString(), QStringLiteral("2027-02-08"));
        QCOMPARE(map.value(QStringLiteral("hijri")).toMap().value(QStringLiteral("month")).toInt(), 9);
        QCOMPARE(map.value(QStringLiteral("hijri")).toMap().value(QStringLiteral("day")).toInt(), 1);
        QCOMPARE(map.value(QStringLiteral("method")).toString(), QStringLiteral("tn_ministry"));
        QCOMPARE(map.value(QStringLiteral("credit")).toMap().value(QStringLiteral("text")).toString(),
                 QStringLiteral("Prayer times by Iqamah"));

        const QVariantList prayers = map.value(QStringLiteral("prayers")).toList();
        QCOMPARE(prayers.size(), 6);
        QStringList keys;
        for (const QVariant &row : prayers)
            keys << row.toMap().value(QStringLiteral("key")).toString();
        QCOMPARE(keys, QStringList({ QStringLiteral("fajr"), QStringLiteral("sunrise"), QStringLiteral("dhuhr"),
                                     QStringLiteral("asr"), QStringLiteral("maghrib"), QStringLiteral("isha") }));

        const QVariantMap next = map.value(QStringLiteral("next")).toMap();
        QVERIFY(next.value(QStringLiteral("seconds")).toInt() > 0);
        QCOMPARE(next.value(QStringLiteral("state")).toString(), QStringLiteral("waitingAdhan"));

        const QVariantMap ramadan = map.value(QStringLiteral("ramadan")).toMap();
        QVERIFY(ramadan.value(QStringLiteral("active")).toBool());
        QCOMPARE(ramadan.value(QStringLiteral("day")).toInt(), 1);
        QVERIFY(!ramadan.value(QStringLiteral("iftar")).toString().isEmpty());

        const QVariantMap event = map.value(QStringLiteral("event")).toMap();
        QCOMPARE(event.value(QStringLiteral("current")).toString(), QStringLiteral("ramadan"));
        QCOMPARE(event.value(QStringLiteral("currentDaysAgo")).toInt(), 0);
    }
};

QTEST_MAIN(MapTest)
#include "tst_map.moc"
