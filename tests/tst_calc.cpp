#include <QtTest>

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimeZone>

#include "Calc.h"
#include "Fixtures.h"
#include "Hijri.h"
#include "Methods.h"

using namespace islamic;

// The local calculation against everything the provider has published: every
// day of every stored payload, and every method of the provider's methods
// list. A single value a minute off fails the suite.
//
// The payloads under tests/fixtures/ were fetched on 2026-12-25 from
// api.iqamah.net (the keyless calculated times) by the commands recorded in
// COMPARE.md: Tunis 2026 and 2027, Makkah (Umm al-Qura, Ramadan's 120 minute
// Isha), London (Moonsighting Committee, hanafi Asr), Tromso 2027 (the polar
// year: a day with nothing but Dhuhr and Asr, a day with Fajr and Isha but no
// sunrise), Oslo midsummer, Karachi (hanafi), Tehran (the 4.5 degree Maghrib),
// Chicago and Auckland (negative and far-eastern time zones), and the
// methods matrix: all 27 methods at Tunis in June and December 2026.

namespace {

CalcParams paramsFromMethodJson(const QJsonObject &method)
{
    CalcParams p;
    p.fajrAngle = method.value(QStringLiteral("fajr")).toDouble(18.0);
    p.ishaAngle = method.value(QStringLiteral("isha")).toDouble(0.0);
    p.ishaInterval = method.value(QStringLiteral("isha_interval")).toInt(0);
    p.ishaIntervalRamadan = method.value(QStringLiteral("isha_interval_ramadan")).toInt(0);
    p.maghribAngle = method.value(QStringLiteral("maghrib")).toDouble(0.0);
    p.asrFactor = method.value(QStringLiteral("asr")).toString() == QLatin1String("hanafi") ? 2.0 : 1.0;
    const QString highlat = method.value(QStringLiteral("highlat")).toString();
    p.highlat = highlat == QLatin1String("seventh_of_the_night")
        ? HighLatitudeRule::SeventhOfTheNight
        : highlat == QLatin1String("twilight_angle") ? HighLatitudeRule::TwilightAngle
                                                     : HighLatitudeRule::MiddleOfTheNight;
    p.moonsighting = method.value(QStringLiteral("id")).toString() == QLatin1String("moonsighting");
    const QJsonObject adj = method.value(QStringLiteral("adjustments")).toObject();
    static const char *keys[] = { "fajr", "sunrise", "dhuhr", "asr", "maghrib", "isha" };
    for (int i = 0; i < kPrayerCount; ++i)
        p.adjustments.at(i) = adj.value(QLatin1String(keys[i])).toInt(0);
    return p;
}

QStringList payloadFiles()
{
    QDir dir(QStringLiteral(FIXTURES_DIR));
    return dir.entryList({ QStringLiteral("year_*.json"), QStringLiteral("month_*.json") },
                         QDir::Files, QDir::Name);
}

QString clockOf(const QDateTime &utc, const QTimeZone &zone)
{
    if (!utc.isValid())
        return QStringLiteral("-");
    return utc.toTimeZone(zone).toString(QStringLiteral("HH:mm"));
}

QJsonObject readJson(const QString &name)
{
    return QJsonDocument::fromJson(test::fixture(name)).object();
}

// Compare one day's six clocks; empty when the day matches.
QString diffOfDay(const QDate &date, const QJsonObject &day, const CalcTimes &times, const QTimeZone &zone)
{
    static const char *keys[] = { "fajr", "sunrise", "dhuhr", "asr", "maghrib", "isha" };
    for (int i = 0; i < kPrayerCount; ++i) {
        const QJsonValue expectedValue = day.value(QLatin1String(keys[i]));
        const QString expected = expectedValue.isNull() ? QStringLiteral("-") : expectedValue.toString();
        const QString got = clockOf(times.utc.at(i), zone);
        if (expected != got) {
            return QStringLiteral("%1 %2: payload %3, ours %4")
                .arg(date.toString(Qt::ISODate), QLatin1String(keys[i]), expected, got);
        }
    }
    return {};
}

} // namespace

class CalcTest : public QObject {
    Q_OBJECT
private slots:
    // Every day of every stored payload: ~26 000 values, zero may differ.
    void everyProviderPayloadMatches()
    {
        const QStringList files = payloadFiles();
        QVERIFY2(files.size() >= 12, "the payload fixtures are missing");

        int days = 0;
        int values = 0;
        QString firstMismatch;
        for (const QString &name : files) {
            const QJsonObject root = readJson(name);
            QVERIFY2(!root.isEmpty(), qPrintable(name));
            const QJsonObject location = root.value(QStringLiteral("location")).toObject();
            const QTimeZone zone(location.value(QStringLiteral("tz")).toString().toUtf8());
            QVERIFY2(zone.isValid(), qPrintable(name));
            const CalcParams params = paramsFromMethodJson(root.value(QStringLiteral("method")).toObject());
            const double lat = location.value(QStringLiteral("lat")).toDouble();
            const double lon = location.value(QStringLiteral("lon")).toDouble();
            QCOMPARE(root.value(QStringLiteral("source")).toObject().value(QStringLiteral("kind")).toString(),
                     QStringLiteral("calculated"));

            for (const QJsonValue &value : root.value(QStringLiteral("days")).toArray()) {
                const QJsonObject day = value.toObject();
                const QDate date = QDate::fromString(day.value(QStringLiteral("date")).toString(), Qt::ISODate);
                QVERIFY(date.isValid());
                const QStringList hijri = day.value(QStringLiteral("hijri")).toString().split(QLatin1Char('-'));
                const int hijriMonth = hijri.size() == 3 ? hijri.at(1).toInt() : 0;
                const CalcTimes times = calculate(date, lat, lon, params, hijriMonth);
                const QString diff = diffOfDay(date, day, times, zone);
                if (diff.isEmpty()) {
                    values += kPrayerCount;
                } else {
                    values += kPrayerCount;
                    if (firstMismatch.isEmpty())
                        firstMismatch = name + QStringLiteral(": ") + diff;
                }
                ++days;
            }
        }
        qInfo("compared %d values on %d days in %d payloads", values, days, int(files.size()));
        QVERIFY2(firstMismatch.isEmpty(), qPrintable(firstMismatch));
        QVERIFY(values > 15000);
    }

    // All 27 methods of the provider's list, June and December 2026 at Tunis,
    // computed from OUR method table (paramsForMethod), not from the payload's
    // own copy: the matrix checks the table as much as the arithmetic.
    void methodMatrixMatches()
    {
        const QJsonObject root = readJson(QStringLiteral("methods_matrix_2026.json"));
        QVERIFY(!root.isEmpty());
        const QJsonObject place = root.value(QStringLiteral("place")).toObject();
        const double lat = place.value(QStringLiteral("lat")).toDouble();
        const double lon = place.value(QStringLiteral("lon")).toDouble();
        const QTimeZone zone(place.value(QStringLiteral("tz")).toString().toUtf8());
        const QString country = root.value(QStringLiteral("country")).toString();
        QCOMPARE(country, QStringLiteral("TN"));

        QSet<QString> seen;
        int values = 0;
        QString firstMismatch;
        for (const QJsonValue &setValue : root.value(QStringLiteral("sets")).toArray()) {
            const QJsonObject set = setValue.toObject();
            const QJsonObject method = set.value(QStringLiteral("method")).toObject();
            const QString id = method.value(QStringLiteral("id")).toString();
            seen.insert(id);

            // The payload embeds the method as the provider describes it; our
            // table must describe the same method.
            const MethodDef *def = calcMethod(id);
            QVERIFY2(def, qPrintable(id));
            const CalcParams params = paramsForMethod(id, country);
            QCOMPARE(params.fajrAngle, method.value(QStringLiteral("fajr")).toDouble());
            if (method.contains(QStringLiteral("isha")))
                QCOMPARE(params.ishaAngle, method.value(QStringLiteral("isha")).toDouble());
            QCOMPARE(params.ishaInterval, method.value(QStringLiteral("isha_interval")).toInt());

            for (const QJsonValue &dayValue : set.value(QStringLiteral("days")).toArray()) {
                const QJsonObject day = dayValue.toObject();
                const QDate date = QDate::fromString(day.value(QStringLiteral("date")).toString(), Qt::ISODate);
                const QStringList hijri = day.value(QStringLiteral("hijri")).toString().split(QLatin1Char('-'));
                const int hijriMonth = hijri.size() == 3 ? hijri.at(1).toInt() : 0;
                const CalcTimes times = calculate(date, lat, lon, params, hijriMonth);
                const QString diff = diffOfDay(date, day, times, zone);
                values += kPrayerCount;
                if (!diff.isEmpty() && firstMismatch.isEmpty())
                    firstMismatch = id + QStringLiteral(": ") + diff;
            }
        }
        QCOMPARE(seen.size(), calcMethods().size());
        qInfo("compared %d values across %d methods", values, int(seen.size()));
        QVERIFY2(firstMismatch.isEmpty(), qPrintable(firstMismatch));
        QVERIFY(values > 9000);
    }

    // The six times of a plain Tunis day, from the stored payload.
    void tunisDayFromThePayload()
    {
        const QJsonObject root = readJson(QStringLiteral("year_2026.json"));
        const CalcParams params = paramsForMethod(QStringLiteral("tn_ministry"), QStringLiteral("TN"));
        const CalcTimes times = calculate(QDate(2026, 12, 25), 34.85, 9.14, params, 7);
        const QTimeZone tunis("Africa/Tunis");
        QCOMPARE(clockOf(times.utc.at(0), tunis), QStringLiteral("05:58"));
        QCOMPARE(clockOf(times.utc.at(1), tunis), QStringLiteral("07:29"));
        QCOMPARE(clockOf(times.utc.at(2), tunis), QStringLiteral("12:30"));
        QCOMPARE(clockOf(times.utc.at(3), tunis), QStringLiteral("15:00"));
        QCOMPARE(clockOf(times.utc.at(4), tunis), QStringLiteral("17:21"));
        QCOMPARE(clockOf(times.utc.at(5), tunis), QStringLiteral("18:49"));
        QVERIFY(!root.isEmpty());   // the fixture the expectations come from is loaded
    }

    // Tromso, the midnight sun: only Dhuhr and Asr exist. Polar night: the sun
    // never rises, so no sunrise and no Maghrib, but Fajr and Isha still do.
    void polarDayAndNight()
    {
        const CalcParams params = paramsForMethod(QStringLiteral("mwl"));
        const QTimeZone oslo("Europe/Oslo");

        const CalcTimes day = calculate(QDate(2027, 6, 21), 69.65, 18.96, params);
        QVERIFY(!day.utc.at(0).isValid());   // Fajr
        QVERIFY(!day.utc.at(1).isValid());   // Sunrise
        QVERIFY(day.utc.at(2).isValid());    // Dhuhr
        QVERIFY(day.utc.at(3).isValid());    // Asr
        QVERIFY(!day.utc.at(4).isValid());   // Maghrib
        QVERIFY(!day.utc.at(5).isValid());   // Isha
        QCOMPARE(clockOf(day.utc.at(2), oslo), QStringLiteral("12:47"));
        QCOMPARE(clockOf(day.utc.at(3), oslo), QStringLiteral("17:58"));

        const CalcTimes night = calculate(QDate(2027, 12, 21), 69.65, 18.96, params);
        QVERIFY(night.utc.at(0).isValid());
        QVERIFY(!night.utc.at(1).isValid());
        QVERIFY(night.utc.at(2).isValid());
        QVERIFY(night.utc.at(3).isValid());
        QVERIFY(!night.utc.at(4).isValid());
        QVERIFY(night.utc.at(5).isValid());
        QCOMPARE(clockOf(night.utc.at(0), oslo), QStringLiteral("06:28"));
        QCOMPARE(clockOf(night.utc.at(2), oslo), QStringLiteral("11:43"));
        QCOMPARE(clockOf(night.utc.at(3), oslo), QStringLiteral("12:14"));
        QCOMPARE(clockOf(night.utc.at(5), oslo), QStringLiteral("16:44"));
    }

    // Oslo's midsummer night is short: the middle-of-the-night rule pulls Fajr
    // to the middle and pushes Isha to the same middle -- they coincide.
    void osloMidsummerFajrAndIshaMeet()
    {
        const CalcParams params = paramsForMethod(QStringLiteral("mwl"));
        const CalcTimes times = calculate(QDate(2027, 6, 21), 59.91, 10.75, params);
        const QTimeZone oslo("Europe/Oslo");
        QVERIFY(times.utc.at(0).isValid());
        QVERIFY(times.utc.at(5).isValid());
        QCOMPARE(clockOf(times.utc.at(0), oslo), QStringLiteral("01:19"));
        QCOMPARE(clockOf(times.utc.at(5), oslo), QStringLiteral("01:19"));
        // To the minute they meet; the seconds differ (the provider's own
        // payload keeps the half second: ...T23:19:00.500Z).
    }

    // Umm al-Qura: Isha 90 minutes after Maghrib, 120 in Ramadan.
    void ummAlQuraRamadanInterval()
    {
        const CalcParams params = paramsForMethod(QStringLiteral("umm_al_qura"));
        QCOMPARE(params.ishaInterval, 90);
        QCOMPARE(params.ishaIntervalRamadan, 120);

        // 1 Ramadan 1448 = 8 February 2027 (the payload's Hijri date).
        const QDate ramadan(2027, 2, 8);
        QCOMPARE(hijriForDate(ramadan).month, 9);
        const CalcTimes inRamadan = calculate(ramadan, 21.42, 39.83, params, 9);
        const CalcTimes outside = calculate(ramadan, 21.42, 39.83, params, 8);
        QVERIFY(inRamadan.utc.at(5).isValid());
        QCOMPARE(inRamadan.utc.at(5), inRamadan.utc.at(4).addSecs(120 * 60));
        QCOMPARE(outside.utc.at(5), outside.utc.at(4).addSecs(90 * 60));
        QCOMPARE(inRamadan.utc.at(5).secsTo(outside.utc.at(5)), -30 * 60);

        // And the stored Makkah payload agrees: Ramadan's day 1 is +120.
        const QJsonObject root = readJson(QStringLiteral("year_makkah_umm_alqura_2027.json"));
        bool found = false;
        for (const QJsonValue &value : root.value(QStringLiteral("days")).toArray()) {
            const QJsonObject day = value.toObject();
            if (day.value(QStringLiteral("date")).toString() != QLatin1String("2027-02-08"))
                continue;
            found = true;
            QCOMPARE(day.value(QStringLiteral("hijri")).toString(), QStringLiteral("1448-09-01"));
            QCOMPARE(day.value(QStringLiteral("isha")).toString(), QStringLiteral("20:15"));
            QCOMPARE(clockOf(inRamadan.utc.at(5), QTimeZone("Asia/Riyadh")), QStringLiteral("20:15"));
        }
        QVERIFY(found);
    }

    // Abu Ishaq al-Shatibi's method of Tehran: Maghrib at 4.5 degrees below
    // the horizon, not at sunset.
    void tehranMaghribFollowsTheAngle()
    {
        const CalcParams tehran = paramsForMethod(QStringLiteral("tehran"));
        QCOMPARE(tehran.maghribAngle, 4.5);

        CalcParams sunsetOnly = tehran;
        sunsetOnly.maghribAngle = 0.0;

        const QDate date(2026, 6, 21);
        const CalcTimes withAngle = calculate(date, 35.69, 51.39, tehran);
        const CalcTimes withSunset = calculate(date, 35.69, 51.39, sunsetOnly);
        QVERIFY(withAngle.utc.at(4).isValid());
        QVERIFY(withSunset.utc.at(4).isValid());
        // Sunset first, then the angle: the Tehran Maghrib is the later one.
        QVERIFY(withAngle.utc.at(4) > withSunset.utc.at(4));
        QVERIFY(withAngle.utc.at(4).secsTo(withAngle.utc.at(5)) > 0);
    }

    // The Singapore method rounds UP to the minute (ihtiyat); the same
    // parameters rounded to the nearest minute are a minute earlier on that
    // morning -- the payload of 2026-06-01 shows 03:14.
    void singaporeRoundsUp()
    {
        CalcParams singapore = paramsForMethod(QStringLiteral("singapore"));
        QVERIFY(singapore.ceilMinute);
        CalcParams nearest = singapore;
        nearest.ceilMinute = false;

        const QDate date(2026, 6, 1);
        const QTimeZone tunis("Africa/Tunis");
        const CalcTimes up = calculate(date, 34.85, 9.14, singapore);
        const CalcTimes near = calculate(date, 34.85, 9.14, nearest);
        QCOMPARE(clockOf(up.utc.at(0), tunis), QStringLiteral("03:14"));
        QCOMPARE(clockOf(near.utc.at(0), tunis), QStringLiteral("03:13"));

        // Every other method keeps the nearest minute.
        QVERIFY(!paramsForMethod(QStringLiteral("mwl")).ceilMinute);
        QVERIFY(!paramsForMethod(QStringLiteral("tn_ministry")).ceilMinute);
        QVERIFY(!paramsForMethod(QStringLiteral("moonsighting")).ceilMinute);
    }

    // Nonsense in, invalid out: no throw, no invented time.
    void rejectsInvalidInput()
    {
        const CalcParams params = paramsForMethod(QStringLiteral("mwl"));
        const CalcTimes empty = calculate(QDate(), 34.85, 9.14, params);
        for (const QDateTime &t : empty.utc)
            QVERIFY(!t.isValid());
        const CalcTimes badLatitude = calculate(QDate(2026, 6, 1), 91.0, 9.14, params);
        for (const QDateTime &t : badLatitude.utc)
            QVERIFY(!t.isValid());
        const CalcTimes badLongitude = calculate(QDate(2026, 6, 1), 34.85, 181.0, params);
        for (const QDateTime &t : badLongitude.utc)
            QVERIFY(!t.isValid());
        // The pole itself: whatever can be computed is on a whole minute, and
        // nothing is NaN-shaped garbage.
        const CalcTimes pole = calculate(QDate(2026, 6, 21), 90.0, 0.0, params);
        for (const QDateTime &t : pole.utc) {
            if (t.isValid())
                QCOMPARE(t.time().second(), 0);
        }
    }

    // Every time the calculation returns sits on a whole minute with zero
    // seconds, and is in order: Fajr < Sunrise < Dhuhr < Asr < Maghrib < Isha.
    void resultsAreWholeMinutesInOrder()
    {
        const CalcParams params = paramsForMethod(QStringLiteral("tn_ministry"));
        QDate date(2026, 1, 1);
        for (int i = 0; i < 365; ++i, date = date.addDays(1)) {
            const CalcTimes times = calculate(date, 34.85, 9.14, params);
            for (const QDateTime &t : times.utc) {
                QVERIFY(t.isValid());
                QCOMPARE(t.time().second(), 0);
            }
            for (int p = 1; p < kPrayerCount; ++p)
                QVERIFY2(times.utc.at(p) > times.utc.at(p - 1),
                         qPrintable(date.toString(Qt::ISODate)));
        }
    }

    // yearFromCalculation gives the same Year the provider's payload parses to:
    // dates, Hijri dates, local clocks, UTC instants, day offsets.
    void calculatedYearEqualsTheProviderPayload()
    {
        struct Case { const char *fixture; const char *method; const char *country; };
        const Case cases[] = {
            { "year_2026.json", "tn_ministry", "TN" },
            { "year_2027.json", "tn_ministry", "TN" },
            { "year_makkah_umm_alqura_2027.json", "umm_al_qura", "SA" },
        };
        for (const Case &c : cases) {
            const QJsonObject root = readJson(QLatin1String(c.fixture));
            const QJsonObject location = root.value(QStringLiteral("location")).toObject();
            const QTimeZone zone(location.value(QStringLiteral("tz")).toString().toUtf8());
            const Year expected = parseYear(test::fixture(QLatin1String(c.fixture)),
                                            QDate::fromString(root.value(QStringLiteral("days")).toArray()
                                                                  .first().toObject()
                                                                  .value(QStringLiteral("date")).toString(),
                                                              Qt::ISODate).year());
            QVERIFY2(expected.ok, qPrintable(expected.error));

            const CalcParams params = paramsForMethod(QLatin1String(c.method), QLatin1String(c.country));
            const Year got = yearFromCalculation(expected.year,
                                                 location.value(QStringLiteral("lat")).toDouble(),
                                                 location.value(QStringLiteral("lon")).toDouble(),
                                                 zone, params, QLatin1String(c.method));
            QVERIFY(got.ok);
            QCOMPARE(got.year, expected.year);
            QCOMPARE(got.timeZone, expected.timeZone);
            QCOMPARE(got.method.id, expected.method.id);
            QVERIFY(got.attributionText.isEmpty());
            QVERIFY(got.attributionUrl.isEmpty());
            QCOMPARE(got.days.size(), expected.days.size());
            for (int i = 0; i < got.days.size(); ++i) {
                const Day &a = got.days.at(i);
                const Day &b = expected.days.at(i);
                QCOMPARE(a.date, b.date);
                QVERIFY(a.hijri == b.hijri);
                for (int p = 0; p < kPrayerCount; ++p) {
                    QCOMPARE(a.prayers.at(p).local, b.prayers.at(p).local);
                    QCOMPARE(a.prayers.at(p).utc, b.prayers.at(p).utc);
                    QCOMPARE(a.prayers.at(p).dayOffset, b.prayers.at(p).dayOffset);
                }
            }
        }
    }

    // The same call twice is the same answer; a year of days is cheap.
    void deterministicAndFast()
    {
        const CalcParams params = paramsForMethod(QStringLiteral("tn_ministry"));
        QElapsedTimer timer;
        timer.start();
        CalcTimes first;
        QDate date(2026, 3, 1);
        for (int i = 0; i < 365; ++i, date = date.addDays(1)) {
            first = calculate(date, 34.85, 9.14, params);
        }
        const qint64 ms = timer.elapsed();
        qInfo("a year of days in %lld ms", static_cast<long long>(ms));
        QVERIFY2(ms < 2000, "365 days of calculation should take well under a second");
        const CalcTimes again = calculate(QDate(2027, 2, 28), 34.85, 9.14, params);
        QCOMPARE(first.utc, again.utc);
    }
};

QTEST_APPLESS_MAIN(CalcTest)
#include "tst_calc.moc"
