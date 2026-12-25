#include <QtTest>
#include <QDir>
#include <QSignalSpy>
#include <QTemporaryDir>

#include "Fixtures.h"
#include "Service.h"

using namespace islamic;

class ServiceTest : public QObject {
    Q_OBJECT
private slots:
    void readsTheCacheBeforeAnyNetwork()
    {
        QTemporaryDir dir;
        Cache cache(dir.path());
        const int thisYear = QDate::currentDate().year();
        const QDate today = QDate::currentDate();
        // Put a payload whose days include today under this year's key, and
        // the following year under the next key, so nothing is fetched.
        const Year year = parseYear(test::fixture(QStringLiteral("year_2026.json")), 2026);
        QVERIFY2(year.ok, qPrintable(year.error));
        const QByteArray body2026 = test::fixture(QStringLiteral("year_2026.json"));
        const QByteArray body2027 = test::fixture(QStringLiteral("year_2027.json"));
        QVERIFY(cache.write(Cache::yearKey(34.85, 9.14, thisYear), body2026));
        QVERIFY(cache.write(Cache::yearKey(34.85, 9.14, thisYear + 1), body2027));

        Service service;
        service.setCacheRoot(dir.path());
        QSignalSpy spy(&service, &Service::dayChanged);
        service.setLocation(34.85261, 9.14391);
        QVERIFY(service.hasLocation());
        QVERIFY(spy.count() > 0);
        QCOMPARE(service.day().value(QStringLiteral("date")).toString(), today.toString(Qt::ISODate));
        QVERIFY(service.day().value(QStringLiteral("prayers")).toList().size() == 6);
    }

    void rejectsNullIsland()
    {
        Service service;
        service.setLocation(0.0, 0.0);
        QVERIFY(!service.hasLocation());
        service.setLocation(qQNaN(), 10.0);
        QVERIFY(!service.hasLocation());
    }

    // "local": the two years come from the calculation, synchronously, with
    // no cache read, no cache write and no network.
    void localSourceBuildsTheDayAtOnce()
    {
        QTemporaryDir dir;
        Service service;
        service.setCacheRoot(dir.path());
        service.setSource(QStringLiteral("local"));
        QCOMPARE(service.source(), QStringLiteral("local"));
        service.setCountry(QStringLiteral("TN"));
        service.setTimeZone(QStringLiteral("Africa/Tunis"));
        service.setLocation(34.85, 9.14);

        const QVariantMap day = service.day();
        QVERIFY(!day.isEmpty());
        QCOMPARE(day.value(QStringLiteral("date")).toString(), service.currentDate().toString(Qt::ISODate));
        QCOMPARE(day.value(QStringLiteral("method")).toString(), QStringLiteral("tn_ministry"));
        QCOMPARE(day.value(QStringLiteral("prayers")).toList().size(), 6);
        // No provider, no credit line.
        QCOMPARE(day.value(QStringLiteral("credit")).toMap().value(QStringLiteral("text")).toString(),
                 QString());
        // Nothing was read from or written to the cache.
        QVERIFY(QDir(dir.path()).entryList(QDir::Files | QDir::Hidden).isEmpty());
        const QVariantMap hijri = day.value(QStringLiteral("hijri")).toMap();
        QVERIFY(hijri.value(QStringLiteral("year")).toInt() > 1400);
        QVERIFY(day.value(QStringLiteral("ramadan")).toMap().contains(QStringLiteral("active")));
    }

    // The country decides the method of the local source: Tunis the ministry,
    // Makkah Umm al-Qura, Britain the Moonsighting Committee, nowhere the
    // fallback.
    void localSourceFollowsTheCountry()
    {
        Service service;
        service.setSource(QStringLiteral("local"));
        service.setTimeZone(QStringLiteral("Africa/Tunis"));
        service.setLocation(34.85, 9.14);
        QCOMPARE(service.day().value(QStringLiteral("method")).toString(), QStringLiteral("mwl"));
        service.setCountry(QStringLiteral("sa"));
        QCOMPARE(service.day().value(QStringLiteral("method")).toString(), QStringLiteral("umm_al_qura"));
        service.setCountry(QStringLiteral("GB"));
        QCOMPARE(service.day().value(QStringLiteral("method")).toString(), QStringLiteral("moonsighting"));
        service.setCountry(QStringLiteral("XX"));
        QCOMPARE(service.day().value(QStringLiteral("method")).toString(), QStringLiteral("mwl"));
    }

    void localSourceClearsWithoutLocation()
    {
        Service service;
        service.setSource(QStringLiteral("local"));
        service.setLocation(34.85, 9.14);
        QVERIFY(!service.day().isEmpty());
        service.clearLocation();
        QVERIFY(service.day().isEmpty());
    }

    void clearLocationEmptiesTheMap()
    {
        QTemporaryDir dir;
        Cache cache(dir.path());
        const int thisYear = QDate::currentDate().year();
        QVERIFY(cache.write(Cache::yearKey(34.85, 9.14, thisYear),
                            test::fixture(QStringLiteral("year_2026.json"))));
        QVERIFY(cache.write(Cache::yearKey(34.85, 9.14, thisYear + 1),
                            test::fixture(QStringLiteral("year_2027.json"))));
        Service service;
        service.setCacheRoot(dir.path());
        service.setLocation(34.85, 9.14);
        service.clearLocation();
        QVERIFY(!service.hasLocation());
        QVERIFY(service.day().isEmpty());
    }
};

QTEST_MAIN(ServiceTest)
#include "tst_service.moc"
