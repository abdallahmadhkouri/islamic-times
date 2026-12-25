#include "Calc.h"

#include "Hijri.h"

#include <QTime>
#include <QTimeZone>

#include <cmath>
#include <limits>

// The astronomy is a line-for-line transcription of batoulapps/adhan (MIT):
// the Java v1.2.1 sources for the formulas (Astronomical, SolarCoordinates,
// SolarTime, PrayerTimes) and the same minute rounding, minute adjustments and
// high-latitude rules. The names and the order of every expression follow the
// original so a reader can put the two side by side.
//
// One deliberate difference from the Java v1 sources: an impossible time does
// not poison the whole day. The provider's payload returns a partial day near
// the poles (Dhuhr and Asr where the sun never rises), so every time is
// computed and left invalid on its own.

namespace islamic {

namespace {

constexpr double kPi = 3.14159265358979323846;

double radians(double degrees) { return degrees * kPi / 180.0; }
double degrees(double radians) { return radians * 180.0 / kPi; }

// java.lang.Math.round(double): floor(x + 0.5).
double javaRound(double value) { return std::floor(value + 0.5); }

// DoubleUtil.normalizeWithBound
double normalizeWithBound(double value, double max)
{
    return value - (max * std::floor(value / max));
}

double unwindAngle(double value) { return normalizeWithBound(value, 360.0); }

double closestAngle(double angle)
{
    if (angle >= -180.0 && angle <= 180.0)
        return angle;
    return angle - (360.0 * javaRound(angle / 360.0));
}

// ---------------------------------------------------------------- Calendrical

double julianDay(int year, int month, int day)
{
    // Astronomical Algorithms page 60, the integer truncations as in Java.
    const int Y = month > 2 ? year : year - 1;
    const int M = month > 2 ? month : month + 12;
    const double D = day;
    const int A = Y / 100;
    const int B = 2 - A + (A / 4);
    const int i0 = static_cast<int>(365.25 * (Y + 4716));
    const int i1 = static_cast<int>(30.6001 * (M + 1));
    return i0 + i1 + D + B - 1524.5;
}

double julianCentury(double jd) { return (jd - 2451545.0) / 36525.0; }

bool isLeapYear(int year)
{
    return year % 4 == 0 && !(year % 100 == 0 && year % 400 != 0);
}

// ---------------------------------------------------------------- Astronomical

double meanSolarLongitude(double T)
{
    return unwindAngle(280.4664567 + (36000.76983 * T) + (0.0003032 * T * T));
}

double meanLunarLongitude(double T)
{
    return unwindAngle(218.3165 + (481267.8813 * T));
}

double ascendingLunarNodeLongitude(double T)
{
    const double term1 = 125.04452;
    const double term2 = 1934.136261 * T;
    const double term3 = 0.0020708 * T * T;
    const double term4 = T * T * T / 450000.0;
    return unwindAngle(term1 - term2 + term3 + term4);
}

double meanSolarAnomaly(double T)
{
    return unwindAngle(357.52911 + (35999.05029 * T) - (0.0001537 * T * T));
}

double solarEquationOfTheCenter(double T, double M)
{
    const double Mrad = radians(M);
    const double term1 = (1.914602 - (0.004817 * T) - (0.000014 * T * T)) * std::sin(Mrad);
    const double term2 = (0.019993 - (0.000101 * T)) * std::sin(2.0 * Mrad);
    const double term3 = 0.000289 * std::sin(3.0 * Mrad);
    return term1 + term2 + term3;
}

double apparentSolarLongitude(double T, double L0)
{
    const double longitude = L0 + solarEquationOfTheCenter(T, meanSolarAnomaly(T));
    const double omega = 125.04 - (1934.136 * T);
    const double lambda = longitude - 0.00569 - (0.00478 * std::sin(radians(omega)));
    return unwindAngle(lambda);
}

double meanObliquityOfTheEcliptic(double T)
{
    return 23.439291 - (0.013004167 * T) - (0.0000001639 * T * T) + (0.0000005036 * T * T * T);
}

double apparentObliquityOfTheEcliptic(double T, double e0)
{
    const double O = 125.04 - (1934.136 * T);
    return e0 + (0.00256 * std::cos(radians(O)));
}

double meanSiderealTime(double T)
{
    const double JD = (T * 36525.0) + 2451545.0;
    const double term1 = 280.46061837;
    const double term2 = 360.98564736629 * (JD - 2451545.0);
    const double term3 = 0.000387933 * T * T;
    const double term4 = T * T * T / 38710000.0;
    return unwindAngle(term1 + term2 + term3 - term4);
}

double nutationInLongitude(double T, double L0, double Lp, double omega)
{
    const double term1 = (-17.2 / 3600.0) * std::sin(radians(omega));
    const double term2 = (1.32 / 3600.0) * std::sin(2.0 * radians(L0));
    const double term3 = (0.23 / 3600.0) * std::sin(2.0 * radians(Lp));
    const double term4 = (0.21 / 3600.0) * std::sin(2.0 * radians(omega));
    return term1 - term2 - term3 + term4;
}

double nutationInObliquity(double T, double L0, double Lp, double omega)
{
    const double term1 = (9.2 / 3600.0) * std::cos(radians(omega));
    const double term2 = (0.57 / 3600.0) * std::cos(2.0 * radians(L0));
    const double term3 = (0.10 / 3600.0) * std::cos(2.0 * radians(Lp));
    const double term4 = (0.09 / 3600.0) * std::cos(2.0 * radians(omega));
    return term1 + term2 + term3 - term4;
}

double altitudeOfCelestialBody(double phi, double delta, double H)
{
    const double term1 = std::sin(radians(phi)) * std::sin(radians(delta));
    const double term2 = std::cos(radians(phi)) * std::cos(radians(delta)) * std::cos(radians(H));
    return degrees(std::asin(term1 + term2));
}

double approximateTransit(double L, double theta0, double alpha2)
{
    const double Lw = L * -1.0;
    return normalizeWithBound((alpha2 + Lw - theta0) / 360.0, 1.0);
}

double interpolate(double y2, double y1, double y3, double n)
{
    const double a = y2 - y1;
    const double b = y3 - y2;
    const double c = b - a;
    return y2 + ((n / 2.0) * (a + b + (n * c)));
}

double interpolateAngles(double y2, double y1, double y3, double n)
{
    const double a = unwindAngle(y2 - y1);
    const double b = unwindAngle(y3 - y2);
    const double c = b - a;
    return y2 + ((n / 2.0) * (a + b + (n * c)));
}

double correctedTransit(double m0, double L, double theta0, double alpha2, double alpha1, double alpha3)
{
    const double Lw = L * -1.0;
    const double theta = unwindAngle(theta0 + (360.985647 * m0));
    const double alpha = unwindAngle(interpolateAngles(alpha2, alpha1, alpha3, m0));
    const double H = closestAngle(theta - Lw - alpha);
    const double dm = H / -360.0;
    return (m0 + dm) * 24.0;
}

double correctedHourAngle(double m0, double h0, double latitude, double longitude, bool afterTransit,
                          double theta0, double alpha2, double alpha1, double alpha3,
                          double delta2, double delta1, double delta3)
{
    const double Lw = longitude * -1.0;
    const double term1 = std::sin(radians(h0))
        - (std::sin(radians(latitude)) * std::sin(radians(delta2)));
    const double term2 = std::cos(radians(latitude)) * std::cos(radians(delta2));
    const double H0 = degrees(std::acos(term1 / term2));
    const double m = afterTransit ? m0 + (H0 / 360.0) : m0 - (H0 / 360.0);
    const double theta = unwindAngle(theta0 + (360.985647 * m));
    const double alpha = unwindAngle(interpolateAngles(alpha2, alpha1, alpha3, m));
    const double delta = interpolate(delta2, delta1, delta3, m);
    const double H = theta - Lw - alpha;
    const double h = altitudeOfCelestialBody(latitude, delta, H);
    const double term3 = h - h0;
    const double term4 = 360.0 * std::cos(radians(delta)) * std::cos(radians(latitude))
        * std::sin(radians(H));
    const double dm = term3 / term4;
    return (m + dm) * 24.0;
}

// ---------------------------------------------------------------- SolarTimes

struct SolarCoordinates {
    double declination = std::numeric_limits<double>::quiet_NaN();
    double rightAscension = std::numeric_limits<double>::quiet_NaN();
    double apparentSiderealTime = std::numeric_limits<double>::quiet_NaN();

    explicit SolarCoordinates(double jd)
    {
        const double T = julianCentury(jd);
        const double L0 = meanSolarLongitude(T);
        const double Lp = meanLunarLongitude(T);
        const double omega = ascendingLunarNodeLongitude(T);
        const double lambda = radians(apparentSolarLongitude(T, L0));

        const double theta0 = meanSiderealTime(T);
        const double dPsi = nutationInLongitude(T, L0, Lp, omega);
        const double dEpsilon = nutationInObliquity(T, L0, Lp, omega);

        const double e0 = meanObliquityOfTheEcliptic(T);
        const double eApp = radians(apparentObliquityOfTheEcliptic(T, e0));

        declination = degrees(std::asin(std::sin(eApp) * std::sin(lambda)));
        rightAscension = unwindAngle(
            degrees(std::atan2(std::cos(eApp) * std::sin(lambda), std::cos(lambda))));
        apparentSiderealTime = theta0 + (((dPsi * 3600.0) * std::cos(radians(e0 + dEpsilon))) / 3600.0);
    }
};

struct SolarTime {
    double transit = std::numeric_limits<double>::quiet_NaN();
    double sunrise = std::numeric_limits<double>::quiet_NaN();
    double sunset = std::numeric_limits<double>::quiet_NaN();

    SolarTime(const QDate &date, double latitude, double longitude)
        : m_latitude(latitude)
        , m_longitude(longitude)
        , prevSolar(julianDay(date.year(), date.month(), date.day()) - 1.0)
        , solar(julianDay(date.year(), date.month(), date.day()))
        , nextSolar(julianDay(date.year(), date.month(), date.day()) + 1.0)
    {
        approximate = approximateTransit(longitude, solar.apparentSiderealTime, solar.rightAscension);
        const double solarAltitude = -50.0 / 60.0;
        transit = correctedTransit(approximate, longitude, solar.apparentSiderealTime,
                                   solar.rightAscension, prevSolar.rightAscension,
                                   nextSolar.rightAscension);
        sunrise = correctedHourAngle(approximate, solarAltitude, latitude, longitude, false,
                                     solar.apparentSiderealTime, solar.rightAscension,
                                     prevSolar.rightAscension, nextSolar.rightAscension,
                                     solar.declination, prevSolar.declination, nextSolar.declination);
        sunset = correctedHourAngle(approximate, solarAltitude, latitude, longitude, true,
                                    solar.apparentSiderealTime, solar.rightAscension,
                                    prevSolar.rightAscension, nextSolar.rightAscension,
                                    solar.declination, prevSolar.declination, nextSolar.declination);
    }

    double hourAngle(double angle, bool afterTransit) const
    {
        return correctedHourAngle(approximate, angle, m_latitude, m_longitude, afterTransit,
                                  solar.apparentSiderealTime, solar.rightAscension,
                                  prevSolar.rightAscension, nextSolar.rightAscension,
                                  solar.declination, prevSolar.declination, nextSolar.declination);
    }

    // Hours from transit, the sun a shadow's length plus its noon shadow.
    double afternoon(double shadowLength) const
    {
        const double tangent = std::fabs(m_latitude - solar.declination);
        const double inverse = shadowLength + std::tan(radians(tangent));
        const double angle = degrees(std::atan(1.0 / inverse));
        return hourAngle(angle, true);
    }

private:
    double m_latitude;
    double m_longitude;
    SolarCoordinates prevSolar;
    SolarCoordinates solar;
    SolarCoordinates nextSolar;
    double approximate = 0.0;
};

// ------------------------------------------------------- Moonsighting Committee

int daysSinceSolstice(int dayOfYear, int year, double latitude)
{
    const int northernOffset = 10;
    const bool leap = isLeapYear(year);
    const int southernOffset = leap ? 173 : 172;
    const int daysInYear = leap ? 366 : 365;

    int days = 0;
    if (latitude >= 0) {
        days = dayOfYear + northernOffset;
        if (days >= daysInYear)
            days = days - daysInYear;
    } else {
        days = dayOfYear - southernOffset;
        if (days < 0)
            days = days + daysInYear;
    }
    return days;
}

double seasonalAdjustment(double a, double b, double c, double d, int daysSince)
{
    if (daysSince < 91)
        return a + (b - a) / 91.0 * daysSince;
    if (daysSince < 137)
        return b + (c - b) / 46.0 * (daysSince - 91);
    if (daysSince < 183)
        return c + (d - c) / 46.0 * (daysSince - 137);
    if (daysSince < 229)
        return d + (c - d) / 46.0 * (daysSince - 183);
    if (daysSince < 275)
        return c + (b - c) / 46.0 * (daysSince - 229);
    return b + (a - b) / 91.0 * (daysSince - 275);
}

// Seconds before sunrise for the Moonsighting Committee's morning twilight.
qint64 seasonAdjustedMorningTwilight(double latitude, int dayOfYear, int year, qint64 sunriseSec)
{
    const double absLat = std::fabs(latitude);
    const double a = 75 + ((28.65 / 55.0) * absLat);
    const double b = 75 + ((19.44 / 55.0) * absLat);
    const double c = 75 + ((32.74 / 55.0) * absLat);
    const double d = 75 + ((48.10 / 55.0) * absLat);
    const double adjustment = seasonalAdjustment(a, b, c, d, daysSinceSolstice(dayOfYear, year, latitude));
    return sunriseSec - static_cast<qint64>(javaRound(adjustment * 60.0));
}

// Seconds after sunset for the Moonsighting Committee's evening twilight.
qint64 seasonAdjustedEveningTwilight(double latitude, int dayOfYear, int year, qint64 sunsetSec)
{
    const double absLat = std::fabs(latitude);
    const double a = 75 + ((25.60 / 55.0) * absLat);
    const double b = 75 + ((2.050 / 55.0) * absLat);
    const double c = 75 - ((9.210 / 55.0) * absLat);
    const double d = 75 + ((6.140 / 55.0) * absLat);
    const double adjustment = seasonalAdjustment(a, b, c, d, daysSinceSolstice(dayOfYear, year, latitude));
    return sunsetSec + static_cast<qint64>(javaRound(adjustment * 60.0));
}

// -------------------------------------------------------- seconds of the day

// TimeComponents.fromDouble: floor to h/m/s, then the seconds of that day's
// value. False when the value is not a real instant (the sun never reaches
// the angle) -- the Java sources use a null TimeComponents for the same case.
bool toDaySeconds(double hours, qint64 *seconds)
{
    if (!std::isfinite(hours))
        return false;
    const double h = std::floor(hours);
    const double m = std::floor((hours - h) * 60.0);
    const double s = std::floor((hours - (h + m / 60.0)) * 3600.0);
    *seconds = static_cast<qint64>(h) * 3600 + static_cast<qint64>(m) * 60 + static_cast<qint64>(s);
    return true;
}

// CalendarUtil.roundedMinute: the whole minute nearest the instant; seconds
// of 30 or more roll the minute up (Math.round(second / 60.0)).
qint64 roundedMinute(qint64 seconds)
{
    qint64 second = ((seconds % 60) + 60) % 60;
    const qint64 base = seconds - second;
    return second >= 30 ? base + 60 : base;
}

// The minute is rounded up whatever the seconds (the Singapore method's
// ihtiyat: a time is given to the minute that begins after it).
qint64 ceiledMinute(qint64 seconds)
{
    qint64 second = ((seconds % 60) + 60) % 60;
    if (second == 0)
        return seconds;
    return seconds - second + 60;
}

QDateTime instantOf(const QDate &date, qint64 seconds)
{
    return QDateTime(date, QTime(0, 0), QTimeZone::utc()).addSecs(seconds);
}

} // namespace

bool isReal(double value) { return std::isfinite(value); }

CalcTimes calculate(const QDate &date, double latitude, double longitude,
                    const CalcParams &p, int hijriMonth)
{
    CalcTimes out;
    if (!date.isValid() || !std::isfinite(latitude) || !std::isfinite(longitude)
        || latitude < -90.0 || latitude > 90.0 || longitude < -180.0 || longitude > 180.0)
        return out;

    const SolarTime solarTime(date, latitude, longitude);
    const SolarTime tomorrowSolarTime(date.addDays(1), latitude, longitude);

    const double transitH = solarTime.transit;
    const double sunriseH = solarTime.sunrise;
    const double sunsetH = solarTime.sunset;
    const double asrH = solarTime.afternoon(p.asrFactor);
    const double fajrH = solarTime.hourAngle(-p.fajrAngle, false);
    const double tomorrowSunriseH = tomorrowSolarTime.sunrise;

    qint64 transit = 0, sunrise = 0, sunset = 0, asr = 0;
    const bool haveTransit = toDaySeconds(transitH, &transit);
    const bool haveSunrise = toDaySeconds(sunriseH, &sunrise);
    const bool haveSunset = toDaySeconds(sunsetH, &sunset);
    const bool haveAsr = toDaySeconds(asrH, &asr);

    qint64 tomorrowSunrise = 0;
    const bool haveTomorrowSunrise = toDaySeconds(tomorrowSunriseH, &tomorrowSunrise);

    // The night: tomorrow's sunrise (on the next day's midnight) minus today's
    // sunset. The Java sources subtract the two dates in milliseconds; the
    // seconds are the same.
    bool haveNight = false;
    qint64 night = 0;
    if (haveSunset && haveTomorrowSunrise) {
        night = 86400 + tomorrowSunrise - sunset;
        haveNight = true;
    }

    int ishaInterval = p.ishaInterval;
    if (ishaInterval > 0 && p.ishaIntervalRamadan > 0 && hijriMonth == 9)
        ishaInterval = p.ishaIntervalRamadan;

    // ---- the raw hour-angle values: false means the sun never reaches the
    // angle that day (a polar day or night), so the time cannot occur.
    qint64 fajr = 0;
    bool haveFajr = toDaySeconds(fajrH, &fajr);
    bool fajrBound = false;

    const double ishaH = ishaInterval <= 0 ? solarTime.hourAngle(-p.ishaAngle, true) : 0.0;
    qint64 isha = 0;
    bool haveIsha = false;
    bool ishaBound = false;
    if (ishaInterval <= 0)
        haveIsha = toDaySeconds(ishaH, &isha);

    qint64 maghrib = sunset;
    bool haveMaghrib = haveSunset;
    double maghribH = sunsetH;
    bool maghribAngleUsed = false;

    if (ishaInterval > 0 && haveMaghrib) {
        isha = maghrib + static_cast<qint64>(ishaInterval) * 60;
        haveIsha = true;
    }

    // The Tehran method's Maghrib: at the method's angle, when the sun's
    // setting reaches it before Isha does.
    if (p.maghribAngle > 0.0 && haveSunset) {
        const double angleH = solarTime.hourAngle(-p.maghribAngle, true);
        qint64 angleMaghrib = 0;
        if (toDaySeconds(angleH, &angleMaghrib)
            && angleMaghrib > sunset && haveIsha && isha > angleMaghrib) {
            maghrib = angleMaghrib;
            maghribH = angleH;
            maghribAngleUsed = true;
        }
    }

    // ---- high-latitude bounds
    if (!p.moonsighting) {
        double portionFajr = 0.5;
        double portionIsha = 0.5;
        switch (p.highlat) {
        case HighLatitudeRule::MiddleOfTheNight:
            portionFajr = 0.5;
            portionIsha = 0.5;
            break;
        case HighLatitudeRule::SeventhOfTheNight:
            portionFajr = 1.0 / 7.0;
            portionIsha = 1.0 / 7.0;
            break;
        case HighLatitudeRule::TwilightAngle:
            portionFajr = p.fajrAngle / 60.0;
            portionIsha = p.ishaAngle / 60.0;
            break;
        }
        if (haveNight && haveSunrise) {
            const qint64 safeFajr = sunrise - static_cast<qint64>(portionFajr * night);
            if (!haveFajr || fajr < safeFajr) {
                fajr = safeFajr;
                haveFajr = true;
                fajrBound = true;
            }
        }
        if (haveNight && haveSunset && ishaInterval <= 0) {
            const qint64 safeIsha = sunset + static_cast<qint64>(portionIsha * night);
            if (!haveIsha || isha > safeIsha) {
                isha = safeIsha;
                haveIsha = true;
                ishaBound = true;
            }
        }
    } else {
        // Moonsighting Committee: a seventh of the night at 55 degrees and
        // above, and its seasonal twilight instead of the night portions.
        if (latitude >= 55.0 && haveNight && haveSunrise) {
            fajr = sunrise - night / 7;
            haveFajr = true;
            fajrBound = true;
        }
        if (latitude >= 55.0 && haveNight && haveSunset && ishaInterval <= 0) {
            isha = sunset + night / 7;
            haveIsha = true;
            ishaBound = true;
        }
        if (haveSunrise) {
            const qint64 safeFajr = seasonAdjustedMorningTwilight(
                latitude, date.dayOfYear(), date.year(), sunrise);
            if (!haveFajr || fajr < safeFajr) {
                fajr = safeFajr;
                haveFajr = true;
                fajrBound = true;
            }
        }
        if (haveSunset && ishaInterval <= 0) {
            const qint64 safeIsha = seasonAdjustedEveningTwilight(
                latitude, date.dayOfYear(), date.year(), sunset);
            if (!haveIsha || isha > safeIsha) {
                isha = safeIsha;
                haveIsha = true;
                ishaBound = true;
            }
        }
    }

    // ---- the method's minute adjustments, then the minute rule
    //
    // The raw values in seconds are kept beside the truncated ones: the
    // Singapore method's ihtiyat rounds the true instant up to the minute
    // that begins after it, so a fraction of a second counts there.
    const bool ok[kPrayerCount] = { haveFajr, haveSunrise, haveTransit, haveAsr, haveMaghrib, haveIsha };
    const qint64 sec[kPrayerCount] = { fajr, sunrise, transit, asr, maghrib, isha };
    const double rawSec[kPrayerCount] = {
        fajrBound ? static_cast<double>(fajr) : fajrH * 3600.0,
        sunriseH * 3600.0,
        transitH * 3600.0,
        asrH * 3600.0,
        maghribAngleUsed ? maghribH * 3600.0 : sunsetH * 3600.0,
        (ishaBound || ishaInterval > 0) ? static_cast<double>(isha) : ishaH * 3600.0,
    };

    for (int i = 0; i < kPrayerCount; ++i) {
        if (!ok[i])
            continue;
        const double adjustment = static_cast<double>(p.adjustments.at(i)) * 60.0;
        if (p.ceilMinute) {
            const double minutes = (rawSec[i] + adjustment) / 60.0;
            const qint64 minute = static_cast<qint64>(std::ceil(minutes - 1e-9));
            out.utc.at(i) = instantOf(date, minute * 60);
        } else {
            const qint64 adjusted = sec[i] + static_cast<qint64>(p.adjustments.at(i)) * 60;
            out.utc.at(i) = instantOf(date, roundedMinute(adjusted));
        }
    }
    return out;
}

} // namespace islamic

namespace islamic {

Year yearFromCalculation(int year, double latitude, double longitude, const QTimeZone &zone,
                         const CalcParams &params, const QString &methodId, const QString &methodName)
{
    Year out;
    out.year = year;
    if (year < 1900 || year > 2100 || !zone.isValid() || !QDate(year, 1, 1).isValid())
        return out;

    out.timeZone = QString::fromUtf8(zone.id());
    out.method.id = methodId;
    out.method.name = methodName;
    out.method.asr = params.asrFactor > 1.5 ? QStringLiteral("hanafi") : QStringLiteral("standard");
    switch (params.highlat) {
    case HighLatitudeRule::SeventhOfTheNight:
        out.method.highlat = QStringLiteral("seventh_of_the_night");
        break;
    case HighLatitudeRule::TwilightAngle:
        out.method.highlat = QStringLiteral("twilight_angle");
        break;
    case HighLatitudeRule::MiddleOfTheNight:
        out.method.highlat = QStringLiteral("middle_of_the_night");
        break;
    }
    out.method.fajrAngle = params.fajrAngle;
    out.method.ishaAngle = params.ishaAngle;
    if (params.ishaInterval > 0)
        out.method.ishaMinutes = params.ishaInterval;

    // Nothing here came from the provider: no credit line.
    out.attributionText.clear();
    out.attributionUrl.clear();

    const QDate start(year, 1, 1);
    out.days.reserve(start.daysInYear());
    for (QDate date = start; date.year() == year; date = date.addDays(1)) {
        const HijriDate hijri = hijriForDate(date);
        const CalcTimes times = calculate(date, latitude, longitude, params, hijri.month);
        Day day;
        day.date = date;
        day.hijri = hijri;
        for (int p = 0; p < kPrayerCount; ++p) {
            if (!times.utc.at(p).isValid())
                continue;
            PrayerTime &slot = day.prayers.at(p);
            slot.utc = times.utc.at(p);
            const QDateTime local = slot.utc.toTimeZone(zone);
            slot.local = local.time();
            slot.dayOffset = static_cast<int>(date.daysTo(local.date()));
        }
        out.days.append(day);
    }
    out.ok = true;
    return out;
}

} // namespace islamic
