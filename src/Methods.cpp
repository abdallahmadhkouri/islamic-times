// One row per method of the provider's methods list (fetched 2026-12-25,
// defaults_version 2026-12-13.1): angles in degrees, the fixed Isha interval in
// minutes, adjustments in minutes in prayer order. Generated, not hand written.
//
// ceilMinute is the Singapore method's ihtiyat: its minutes are rounded up
// (measured against the provider's payload, 2026-12-25).

#include "Methods.h"

namespace islamic {

namespace {

struct MethodRow {
    const char *id;
    const char *name;
    double fajrAngle;
    double ishaAngle;
    int ishaInterval;
    int ishaIntervalRamadan;
    double maghribAngle;
    const char *asr;
    const char *highlat;
    int adjustments[6];
    bool moonsighting;
    bool ceilMinute;
};

const MethodRow kMethods[] = {
    { "mwl", "Muslim World League", 18.0, 17.0, 0, 0, 0.0, "", "", { 0, 0, 1, 0, 0, 0 }, false, false },
    { "isna", "Islamic Society of North America", 15.0, 15.0, 0, 0, 0.0, "", "", { 0, 0, 1, 0, 0, 0 }, false, false },
    { "egyptian", "Egyptian General Authority of Survey", 19.5, 17.5, 0, 0, 0.0, "", "", { 0, 0, 1, 0, 0, 0 }, false, false },
    { "karachi", "University of Islamic Sciences, Karachi", 18.0, 18.0, 0, 0, 0.0, "", "", { 0, 0, 1, 0, 0, 0 }, false, false },
    { "umm_al_qura", "Umm al-Qura University, Makkah", 18.5, 0.0, 90, 120, 0.0, "", "", { 0, 0, 0, 0, 0, 0 }, false, false },
    { "dubai", "Dubai", 18.2, 18.2, 0, 0, 0.0, "", "", { 0, -3, 3, 3, 3, 0 }, false, false },
    { "kuwait", "Kuwait", 18.0, 17.5, 0, 0, 0.0, "", "", { 0, 0, 0, 0, 0, 0 }, false, false },
    { "qatar", "Qatar", 18.0, 0.0, 90, 0, 0.0, "", "", { 0, 0, 0, 0, 0, 0 }, false, false },
    { "singapore", "Majlis Ugama Islam Singapura", 20.0, 18.0, 0, 0, 0.0, "", "", { 0, 0, 1, 0, 0, 0 }, false, true },
    { "turkey", "Diyanet İşleri Başkanlığı, Turkey", 18.0, 17.0, 0, 0, 0.0, "standard", "", { 0, -7, 5, 4, 7, 0 }, false, false },
    { "tehran", "Institute of Geophysics, University of Tehran", 17.7, 14.0, 0, 0, 4.5, "", "", { 0, 0, 0, 0, 0, 0 }, false, false },
    { "moonsighting", "Moonsighting Committee Worldwide", 18.0, 18.0, 0, 0, 0.0, "", "", { 0, 0, 5, 0, 3, 0 }, true, false },
    { "jakim", "JAKIM, Malaysia", 18.0, 18.0, 0, 0, 0.0, "standard", "", { 2, 0, 2, 2, 2, 2 }, false, false },
    { "muis", "MUIS, Singapore", 20.0, 18.0, 0, 0, 0.0, "standard", "", { 0, 0, 2, 1, 1, 1 }, false, false },
    { "kemenag", "Kemenag, Indonesia", 20.0, 18.0, 0, 0, 0.0, "standard", "", { 2, -3, 4, 3, 3, 3 }, false, false },
    { "muftyat", "Muftyat, Kazakhstan", 15.0, 15.0, 0, 0, 0.0, "hanafi", "twilight_angle", { 0, -3, 3, 3, 3, 0 }, false, false },
    { "habous", "Habous, Morocco", 19.0, 17.0, 0, 0, 0.0, "standard", "", { 0, -3, 5, 1, 4, 0 }, false, false },
    { "uz_board", "Muslim Board of Uzbekistan", 15.5, 15.0, 0, 0, 0.0, "hanafi", "", { 1, 1, 5, 0, 2, 1 }, false, false },
    { "kg_muftiyat", "Muftiyat of Kyrgyzstan", 18.0, 16.0, 0, 0, 0.0, "hanafi", "", { 0, 0, 0, 1, 6, 0 }, false, false },
    { "az_qmi", "Caucasus Muslims Board, Azerbaijan", 16.0, 15.0, 0, 0, 0.0, "hanafi", "", { 0, 0, 0, 0, 15, 0 }, false, false },
    { "ru_dumrf", "DUM RF, Russia", 18.0, 15.0, 0, 0, 0.0, "standard", "", { 0, -5, 5, 1, 4, 0 }, false, false },
    { "za_jamiat", "Jamiatul Ulama KZN, South Africa", 18.0, 18.0, 0, 0, 0.0, "hanafi", "", { 0, 0, 5, 0, 0, 0 }, false, false },
    { "tn_ministry", "Ministry of Religious Affairs, Tunisia", 18.0, 18.0, 0, 0, 0.0, "standard", "", { 0, 0, 7, 0, 3, 0 }, false, false },
    { "jo_iftaa", "Iftaa Department, Jordan", 18.0, 18.0, 0, 0, 0.0, "standard", "", { 0, -6, 1, 1, 7, 1 }, false, false },
    { "lk_acju", "ACJU, Sri Lanka", 19.8, 18.2, 0, 0, 0.0, "standard", "", { 0, 0, 1, 1, 1, 0 }, false, false },
    { "om_mara", "Ministry of Endowments and Religious Affairs, Oman", 18.0, 18.0, 0, 0, 0.0, "standard", "", { 0, 0, 5, 5, 5, 0 }, false, false },
    { "dz_marw", "Ministry of Religious Affairs and Wakfs, Algeria", 18.0, 17.0, 0, 0, 0.0, "standard", "", { 1, 1, 1, 1, 4, 1 }, false, false },
};

struct CountryRow {
    const char *country;
    const char *method;
    const char *asr;
    double ishaAngle;   // > 0: the country's own Isha angle over the method's
};

const CountryRow kCountries[] = {
    { "AE", "dubai", "standard", 0.0 },
    { "AF", "karachi", "hanafi", 0.0 },
    { "AZ", "az_qmi", "hanafi", 0.0 },
    { "BD", "karachi", "hanafi", 0.0 },
    { "BN", "singapore", "standard", 0.0 },
    { "CA", "isna", "standard", 0.0 },
    { "DE", "mwl", "standard", 16.5 },
    { "EG", "egyptian", "standard", 0.0 },
    { "GB", "moonsighting", "hanafi", 0.0 },
    { "ID", "kemenag", "standard", 0.0 },
    { "IN", "karachi", "hanafi", 0.0 },
    { "IR", "tehran", "standard", 0.0 },
    { "JO", "jo_iftaa", "standard", 0.0 },
    { "KG", "kg_muftiyat", "hanafi", 0.0 },
    { "KW", "kuwait", "standard", 0.0 },
    { "KZ", "muftyat", "hanafi", 0.0 },
    { "LK", "lk_acju", "standard", 0.0 },
    { "LY", "egyptian", "standard", 0.0 },
    { "MA", "habous", "standard", 0.0 },
    { "MY", "jakim", "standard", 0.0 },
    { "OM", "om_mara", "standard", 0.0 },
    { "PK", "karachi", "hanafi", 0.0 },
    { "QA", "qatar", "standard", 0.0 },
    { "RU", "ru_dumrf", "standard", 0.0 },
    { "SA", "umm_al_qura", "standard", 0.0 },
    { "SD", "egyptian", "standard", 0.0 },
    { "SG", "muis", "standard", 0.0 },
    { "TN", "tn_ministry", "standard", 0.0 },
    { "TR", "turkey", "standard", 0.0 },
    { "US", "isna", "standard", 0.0 },
    { "UZ", "uz_board", "hanafi", 0.0 },
    { "YE", "umm_al_qura", "standard", 0.0 },
    { "ZA", "za_jamiat", "hanafi", 0.0 },
};

struct RegionRow { const char *key; const char *asr; };
const RegionRow kRegions[] = {
    { "RU-TA", "hanafi" },
    { "ZA-WC", "standard" },
};

const char kFallbackMethod[] = "mwl";
const char kFallbackAsr[] = "standard";

HighLatitudeRule ruleFromId(const char *id)
{
    const QString text = QString::fromLatin1(id);
    if (text == QLatin1String("seventh_of_the_night"))
        return HighLatitudeRule::SeventhOfTheNight;
    if (text == QLatin1String("twilight_angle"))
        return HighLatitudeRule::TwilightAngle;
    return HighLatitudeRule::MiddleOfTheNight;
}

const CountryRow *countryRow(const QString &country)
{
    for (const CountryRow &row : kCountries) {
        if (country.compare(QLatin1String(row.country), Qt::CaseInsensitive) == 0)
            return &row;
    }
    return nullptr;
}

const RegionRow *regionRow(const QString &country, const QString &region)
{
    QString key = region;
    if (!country.isEmpty() && !region.contains(QLatin1Char('-')))
        key = country + QLatin1Char('-') + region;
    for (const RegionRow &row : kRegions) {
        if (key.compare(QLatin1String(row.key), Qt::CaseInsensitive) == 0)
            return &row;
    }
    return nullptr;
}

double asrFactorOf(const QString &asr)
{
    return asr.compare(QLatin1String("hanafi"), Qt::CaseInsensitive) == 0 ? 2.0 : 1.0;
}

} // namespace

const QVector<MethodDef> &calcMethods()
{
    static const QVector<MethodDef> methods = []() {
        QVector<MethodDef> out;
        out.reserve(int(sizeof(kMethods) / sizeof(kMethods[0])));
        for (const MethodRow &row : kMethods) {
            MethodDef def;
            def.id = QString::fromLatin1(row.id);
            def.name = QString::fromLatin1(row.name);
            def.asr = QString::fromLatin1(row.asr);
            CalcParams &p = def.params;
            p.fajrAngle = row.fajrAngle;
            p.ishaAngle = row.ishaAngle;
            p.ishaInterval = row.ishaInterval;
            p.ishaIntervalRamadan = row.ishaIntervalRamadan;
            p.maghribAngle = row.maghribAngle;
            p.highlat = ruleFromId(row.highlat);
            p.moonsighting = row.moonsighting;
            p.ceilMinute = row.ceilMinute;
            for (int i = 0; i < kPrayerCount; ++i)
                p.adjustments.at(i) = row.adjustments[i];
            if (!def.asr.isEmpty())
                p.asrFactor = asrFactorOf(def.asr);
            out.append(def);
        }
        return out;
    }();
    return methods;
}

const MethodDef *calcMethod(const QString &id)
{
    const QVector<MethodDef> &methods = calcMethods();
    for (const MethodDef &method : methods) {
        if (method.id == id)
            return &method;
    }
    return nullptr;
}

QString defaultMethodId(const QString &country, const QString &region)
{
    Q_UNUSED(region);
    if (const CountryRow *row = countryRow(country))
        return QString::fromLatin1(row->method);
    return QString::fromLatin1(kFallbackMethod);
}

CalcParams paramsForMethod(const QString &methodId, const QString &country, const QString &region)
{
    const MethodDef *def = calcMethod(methodId);
    if (!def)
        return paramsForCountry(country, region);

    CalcParams p = def->params;
    QString asr = def->asr;
    if (asr.isEmpty()) {
        if (const RegionRow *row = regionRow(country, region))
            asr = QString::fromLatin1(row->asr);
        else if (const CountryRow *row = countryRow(country))
            asr = QString::fromLatin1(row->asr);
        else
            asr = QString::fromLatin1(kFallbackAsr);
    }
    p.asrFactor = asrFactorOf(asr);
    return p;
}

CalcParams paramsForCountry(const QString &country, const QString &region)
{
    const CountryRow *row = countryRow(country);
    const QString methodId = row ? QString::fromLatin1(row->method) : QString::fromLatin1(kFallbackMethod);
    const MethodDef *def = calcMethod(methodId);
    CalcParams p = def ? def->params : CalcParams();

    QString asr = row ? QString::fromLatin1(row->asr) : QString::fromLatin1(kFallbackAsr);
    if (const RegionRow *regionOverride = regionRow(country, region))
        asr = QString::fromLatin1(regionOverride->asr);
    p.asrFactor = asrFactorOf(asr);

    if (row && row->ishaAngle > 0.0)
        p.ishaAngle = row->ishaAngle;

    return p;
}

} // namespace islamic
