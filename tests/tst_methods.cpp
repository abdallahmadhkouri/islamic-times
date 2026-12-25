#include <QtTest>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

#include "Fixtures.h"
#include "Methods.h"

using namespace islamic;

// The method table: the provider's 27 methods and its country defaults, read
// from the same methods list the provider serves, and checked against the
// copies every payload carries.
class MethodsTest : public QObject {
    Q_OBJECT
private slots:
    void hasEveryMethodOnce()
    {
        const QStringList expected = {
            "mwl", "isna", "egyptian", "karachi", "umm_al_qura", "dubai", "kuwait", "qatar",
            "singapore", "turkey", "tehran", "moonsighting", "jakim", "muis", "kemenag", "muftyat",
            "habous", "uz_board", "kg_muftiyat", "az_qmi", "ru_dumrf", "za_jamiat", "tn_ministry",
            "jo_iftaa", "lk_acju", "om_mara", "dz_marw"
        };
        QCOMPARE(calcMethods().size(), expected.size());
        QSet<QString> seen;
        for (const MethodDef &method : calcMethods()) {
            QVERIFY(!method.id.isEmpty());
            QVERIFY(!method.name.isEmpty());
            QVERIFY2(!seen.contains(method.id), qPrintable(method.id));
            seen.insert(method.id);
        }
        for (const QString &id : expected) {
            const MethodDef *def = calcMethod(id);
            QVERIFY2(def, qPrintable(id));
            QCOMPARE(def->id, id);
        }
        QVERIFY(!calcMethod(QStringLiteral("nope")));
        QVERIFY(!calcMethod(QString()));
    }

    void anglesIntervalsAndAdjustments()
    {
        // Tunisia's Ministry: 18/18, Dhuhr seven minutes after transit,
        // Maghrib three after sunset, standard Asr.
        const CalcParams tunis = paramsForMethod(QStringLiteral("tn_ministry"));
        QCOMPARE(tunis.fajrAngle, 18.0);
        QCOMPARE(tunis.ishaAngle, 18.0);
        QCOMPARE(tunis.ishaInterval, 0);
        QCOMPARE(tunis.asrFactor, 1.0);
        QCOMPARE(tunis.highlat, HighLatitudeRule::MiddleOfTheNight);
        QCOMPARE(tunis.adjustments, (std::array<int, 6> { 0, 0, 7, 0, 3, 0 }));
        QCOMPARE(calcMethod(QStringLiteral("tn_ministry"))->asr, QStringLiteral("standard"));

        // Umm al-Qura: 18.5 degrees Fajr, Isha 90 minutes after Maghrib, 120
        // in Ramadan.
        const CalcParams umm = paramsForMethod(QStringLiteral("umm_al_qura"));
        QCOMPARE(umm.fajrAngle, 18.5);
        QCOMPARE(umm.ishaInterval, 90);
        QCOMPARE(umm.ishaIntervalRamadan, 120);

        // Qatar: 18 degrees Fajr, Isha 90 minutes after Maghrib.
        const CalcParams qatar = paramsForMethod(QStringLiteral("qatar"));
        QCOMPARE(qatar.fajrAngle, 18.0);
        QCOMPARE(qatar.ishaInterval, 90);
        QVERIFY(qatar.ishaAngle == 0.0);

        // Tehran: 17.7 / 14 degrees and Maghrib 4.5 degrees below the horizon.
        const CalcParams tehran = paramsForMethod(QStringLiteral("tehran"));
        QCOMPARE(tehran.fajrAngle, 17.7);
        QCOMPARE(tehran.ishaAngle, 14.0);
        QCOMPARE(tehran.maghribAngle, 4.5);

        // Moonsighting Committee: the seasonal rule, not the night portions.
        const CalcParams moon = paramsForMethod(QStringLiteral("moonsighting"));
        QVERIFY(moon.moonsighting);
        QCOMPARE(moon.fajrAngle, 18.0);
        QCOMPARE(moon.ishaAngle, 18.0);
        QCOMPARE(moon.adjustments, (std::array<int, 6> { 0, 0, 5, 0, 3, 0 }));

        // Singapore: the minutes round up (ihtiyat).
        const CalcParams singapore = paramsForMethod(QStringLiteral("singapore"));
        QVERIFY(singapore.ceilMinute);
        QCOMPARE(singapore.fajrAngle, 20.0);
        QCOMPARE(singapore.ishaAngle, 18.0);

        // JAKIM: 18/18 with two minutes of ihtiyat on every time but sunrise.
        const CalcParams jakim = paramsForMethod(QStringLiteral("jakim"));
        QCOMPARE(jakim.adjustments, (std::array<int, 6> { 2, 0, 2, 2, 2, 2 }));
        QCOMPARE(jakim.asrFactor, 1.0);

        // Diyanet: 18/17, sunrise seven minutes early, Dhuhr +5, Asr +4,
        // Maghrib +7.
        const CalcParams turkey = paramsForMethod(QStringLiteral("turkey"));
        QCOMPARE(turkey.fajrAngle, 18.0);
        QCOMPARE(turkey.ishaAngle, 17.0);
        QCOMPARE(turkey.adjustments, (std::array<int, 6> { 0, -7, 5, 4, 7, 0 }));

        // Kazakhstan: hanafi Asr and the twilight-angle high-latitude rule.
        const CalcParams muftyat = paramsForMethod(QStringLiteral("muftyat"));
        QCOMPARE(muftyat.asrFactor, 2.0);
        QCOMPARE(muftyat.highlat, HighLatitudeRule::TwilightAngle);
        QCOMPARE(muftyat.fajrAngle, 15.0);

        // Dubai: 18.2/18.2 with adjustments on sunrise and all three later.
        const CalcParams dubai = paramsForMethod(QStringLiteral("dubai"));
        QCOMPARE(dubai.fajrAngle, 18.2);
        QCOMPARE(dubai.adjustments, (std::array<int, 6> { 0, -3, 3, 3, 3, 0 }));

        // Every method's defaults are plausible: angles in range, and a
        // method either has an Isha angle or an interval, never neither.
        for (const MethodDef &method : calcMethods()) {
            const CalcParams &p = method.params;
            QVERIFY2(p.fajrAngle > 0.0 && p.fajrAngle <= 30.0, qPrintable(method.id));
            QVERIFY2(p.ishaInterval > 0 || (p.ishaAngle > 0.0 && p.ishaAngle <= 30.0), qPrintable(method.id));
            QVERIFY(p.asrFactor == 1.0 || p.asrFactor == 2.0);
        }
    }

    void countryDefaults()
    {
        QCOMPARE(defaultMethodId(QStringLiteral("TN")), QStringLiteral("tn_ministry"));
        QCOMPARE(defaultMethodId(QStringLiteral("SA")), QStringLiteral("umm_al_qura"));
        QCOMPARE(defaultMethodId(QStringLiteral("TR")), QStringLiteral("turkey"));
        QCOMPARE(defaultMethodId(QStringLiteral("GB")), QStringLiteral("moonsighting"));
        QCOMPARE(defaultMethodId(QStringLiteral("DE")), QStringLiteral("mwl"));
        QCOMPARE(defaultMethodId(QStringLiteral("US")), QStringLiteral("isna"));
        QCOMPARE(defaultMethodId(QStringLiteral("PK")), QStringLiteral("karachi"));
        QCOMPARE(defaultMethodId(QStringLiteral("MA")), QStringLiteral("habous"));
        // Unknown country: the fallback method.
        QCOMPARE(defaultMethodId(QStringLiteral("XX")), QStringLiteral("mwl"));
        // Lower case is fine too.
        QCOMPARE(defaultMethodId(QStringLiteral("tn")), QStringLiteral("tn_ministry"));

        // Germany: the country default carries its own Isha angle, 16.5.
        CalcParams germany = paramsForCountry(QStringLiteral("DE"));
        QCOMPARE(germany.fajrAngle, 18.0);
        QCOMPARE(germany.ishaAngle, 16.5);
        QCOMPARE(germany.asrFactor, 1.0);

        // Tunisia's default is the ministry's method unchanged.
        const CalcParams tunis = paramsForCountry(QStringLiteral("TN"));
        const CalcParams tunisMethod = paramsForMethod(QStringLiteral("tn_ministry"));
        QCOMPARE(tunis.fajrAngle, tunisMethod.fajrAngle);
        QCOMPARE(tunis.ishaAngle, tunisMethod.ishaAngle);
        QCOMPARE(tunis.adjustments, tunisMethod.adjustments);
        QCOMPARE(tunis.asrFactor, tunisMethod.asrFactor);

        // Unknown country -> MWL with standard Asr.
        const CalcParams unknown = paramsForCountry(QStringLiteral("XX"));
        QCOMPARE(unknown.fajrAngle, 18.0);
        QCOMPARE(unknown.ishaAngle, 17.0);
        QCOMPARE(unknown.asrFactor, 1.0);

        // Saudi Arabia: Umm al-Qura with the Ramadan interval kept.
        const CalcParams saudi = paramsForCountry(QStringLiteral("SA"));
        QCOMPARE(saudi.ishaInterval, 90);
        QCOMPARE(saudi.ishaIntervalRamadan, 120);

        // Great Britain: Moonsighting Committee with hanafi Asr.
        const CalcParams britain = paramsForCountry(QStringLiteral("GB"));
        QVERIFY(britain.moonsighting);
        QCOMPARE(britain.asrFactor, 2.0);
    }

    void asrAndRegionResolution()
    {
        // A method carrying its own Asr keeps it whatever the country.
        QCOMPARE(paramsForMethod(QStringLiteral("turkey"), QStringLiteral("TN")).asrFactor, 1.0);
        QCOMPARE(paramsForMethod(QStringLiteral("muftyat"), QStringLiteral("TN")).asrFactor, 2.0);

        // A method without one takes the country's: MWL in Britain is hanafi
        // (the provider's own answer for method=mwl at London, 2026-12-25).
        QCOMPARE(paramsForMethod(QStringLiteral("mwl"), QStringLiteral("GB")).asrFactor, 2.0);
        QCOMPARE(paramsForMethod(QStringLiteral("mwl"), QStringLiteral("TN")).asrFactor, 1.0);
        QCOMPARE(paramsForMethod(QStringLiteral("mwl"), QStringLiteral("PK")).asrFactor, 2.0);
        QCOMPARE(paramsForMethod(QStringLiteral("mwl")).asrFactor, 1.0);   // no country: standard

        // A method the table does not know falls back to the country's method.
        const CalcParams fallback = paramsForMethod(QStringLiteral("nope"), QStringLiteral("TN"));
        const CalcParams tunis = paramsForCountry(QStringLiteral("TN"));
        QCOMPARE(fallback.fajrAngle, tunis.fajrAngle);
        QCOMPARE(fallback.adjustments, tunis.adjustments);

        // The two province overrides: Tatarstan is hanafi where Russia is
        // standard; the Western Cape is standard where South Africa is hanafi.
        QCOMPARE(paramsForCountry(QStringLiteral("RU")).asrFactor, 1.0);
        QCOMPARE(paramsForCountry(QStringLiteral("RU"), QStringLiteral("TA")).asrFactor, 2.0);
        QCOMPARE(paramsForCountry(QStringLiteral("RU"), QStringLiteral("RU-TA")).asrFactor, 2.0);
        QCOMPARE(paramsForCountry(QStringLiteral("ZA")).asrFactor, 2.0);
        QCOMPARE(paramsForCountry(QStringLiteral("ZA"), QStringLiteral("WC")).asrFactor, 1.0);
        // A region of another country changes nothing.
        QCOMPARE(paramsForCountry(QStringLiteral("TN"), QStringLiteral("TA")).asrFactor, 1.0);
    }

    // Every method block the provider put in its own responses must equal
    // the table here, field by field.
    void tableEqualsTheProvidersCopies()
    {
        const QJsonObject root = QJsonDocument::fromJson(
            test::fixture(QStringLiteral("methods_matrix_2026.json"))).object();
        const QJsonArray sets = root.value(QStringLiteral("sets")).toArray();
        QVERIFY(sets.size() >= 54);
        const QString country = root.value(QStringLiteral("country")).toString();
        static const char *keys[] = { "fajr", "sunrise", "dhuhr", "asr", "maghrib", "isha" };

        int checked = 0;
        for (const QJsonValue &setValue : sets) {
            const QJsonObject method = setValue.toObject().value(QStringLiteral("method")).toObject();
            const QString id = method.value(QStringLiteral("id")).toString();
            const MethodDef *def = calcMethod(id);
            QVERIFY2(def, qPrintable(id));
            const CalcParams params = paramsForMethod(id, country);

            QCOMPARE(params.fajrAngle, method.value(QStringLiteral("fajr")).toDouble());
            if (method.contains(QStringLiteral("isha")))
                QCOMPARE(params.ishaAngle, method.value(QStringLiteral("isha")).toDouble());
            QCOMPARE(params.ishaInterval, method.value(QStringLiteral("isha_interval")).toInt());
            QCOMPARE(params.ishaIntervalRamadan, method.value(QStringLiteral("isha_interval_ramadan")).toInt());
            QCOMPARE(params.maghribAngle, method.value(QStringLiteral("maghrib")).toDouble());

            const QJsonObject adj = method.value(QStringLiteral("adjustments")).toObject();
            std::array<int, 6> expected { 0, 0, 0, 0, 0, 0 };
            for (int i = 0; i < kPrayerCount; ++i)
                expected.at(i) = adj.value(QLatin1String(keys[i])).toInt(0);
            QCOMPARE(params.adjustments, expected);

            const QString highlat = method.value(QStringLiteral("highlat")).toString();
            const HighLatitudeRule expectedRule = highlat == QLatin1String("seventh_of_the_night")
                ? HighLatitudeRule::SeventhOfTheNight
                : highlat == QLatin1String("twilight_angle") ? HighLatitudeRule::TwilightAngle
                                                             : HighLatitudeRule::MiddleOfTheNight;
            QCOMPARE(params.highlat, expectedRule);
            QCOMPARE(params.moonsighting, id == QLatin1String("moonsighting"));

            // Asr: the payload says what the provider applied; our resolution
            // must give the same shadow length.
            QCOMPARE(params.asrFactor,
                     method.value(QStringLiteral("asr")).toString() == QLatin1String("hanafi") ? 2.0 : 1.0);
            ++checked;
        }
        qInfo("method tables compared with %d provider responses", checked);
    }
};

QTEST_APPLESS_MAIN(MethodsTest)
#include "tst_methods.moc"
