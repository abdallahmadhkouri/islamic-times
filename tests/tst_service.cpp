#include <QtTest>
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
