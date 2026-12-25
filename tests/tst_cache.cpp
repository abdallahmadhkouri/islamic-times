#include <QtTest>

#include "Cache.h"

using namespace islamic;

class CacheTest : public QObject {
    Q_OBJECT
private slots:
    void keyIsAPlainFileName_data()
    {
        QTest::addColumn<double>("lat");
        QTest::addColumn<double>("lon");
        QTest::addColumn<QString>("expected");
        QTest::newRow("tunis") << 34.85261 << 9.14391 << QStringLiteral("year_2027_lat34.85_lon9.14.json");
        QTest::newRow("west") << -34.85 << -9.14 << QStringLiteral("year_2027_latm34.85_lonm9.14.json");
    }
    void keyIsAPlainFileName()
    {
        QFETCH(double, lat);
        QFETCH(double, lon);
        QFETCH(QString, expected);
        QCOMPARE(Cache::yearKey(lat, lon, 2027), expected);
    }

    void storesAndReads()
    {
        QTemporaryDir dir;
        Cache cache(dir.filePath(QStringLiteral("store")));
        const QString key = Cache::yearKey(34.85, 9.14, 2027);
        QVERIFY(cache.read(key).isEmpty());
        QCOMPARE(cache.ageSeconds(key), qint64(-1));

        QVERIFY(cache.write(key, QByteArrayLiteral("{\"days\":[]}")));
        QCOMPARE(cache.read(key), QByteArrayLiteral("{\"days\":[]}"));
        const qint64 age = cache.ageSeconds(key);
        QVERIFY(age >= 0 && age < 60);
        QVERIFY(!cache.write(key, QByteArray()));
    }
};

QTEST_MAIN(CacheTest)
#include "tst_cache.moc"
