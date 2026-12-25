#pragma once

#include "Types.h"
#include "Year.h"

#include <QDate>
#include <QDateTime>
#include <QTimeZone>

#include <array>

namespace islamic {

// How Fajr and Isha are bounded where twilight does not end: the three rules
// of the adhan calculation library.
enum class HighLatitudeRule {
    MiddleOfTheNight,   // Fajr not before the middle of the night, Isha not after it
    SeventhOfTheNight,  // ... the last / first seventh of the night
    TwilightAngle       // ... fajrAngle/60 and ishaAngle/60 of the night
};

// One calculation method as parameters: the angles, the fixed Isha interval if
// the method keeps one (Umm al-Qura: 90 minutes, 120 in Ramadan), the minute
// adjustments, the Asr shadow length and the high-latitude rule. Every field
// is data the provider publishes in its methods list.
struct CalcParams {
    double fajrAngle = 18.0;
    double ishaAngle = 18.0;        // degrees; unused when ishaInterval > 0
    int ishaInterval = 0;           // minutes after Maghrib; 0 = use ishaAngle
    int ishaIntervalRamadan = 0;    // when > 0, minutes after Maghrib during Ramadan
    double maghribAngle = 0.0;      // > 0: Maghrib at this angle below the horizon instead of sunset
    double asrFactor = 1.0;         // 1.0 standard (Shafi, Maliki, Hanbali), 2.0 Hanafi
    HighLatitudeRule highlat = HighLatitudeRule::MiddleOfTheNight;
    bool moonsighting = false;      // Moonsighting Committee: seasonal twilight instead of night portions
    bool ceilMinute = false;        // Singapore: the minute is rounded up (ihtiyat), not to the nearest
    std::array<int, kPrayerCount> adjustments { 0, 0, 0, 0, 0, 0 };  // minutes per prayer, in PrayerKey order
};

// The six times of one Gregorian date at a place, as UTC instants. An invalid
// QDateTime is a time that cannot occur that day (the sun never reaches the
// angle: a polar day or night), exactly as the provider's payload leaves it
// null.
struct CalcTimes {
    std::array<QDateTime, kPrayerCount> utc;
};

// The prayer-time calculation: the astronomy of batoulapps/adhan (MIT), the
// library the provider's own calculated times follow, transcribed into C++.
// `date` is the calendar date at the place; the instants returned are UTC.
// `hijriMonth` (1..12) is only read by a method whose Isha interval changes
// in Ramadan (Umm al-Qura); pass 0 when unknown.
CalcTimes calculate(const QDate &date, double latitude, double longitude,
                    const CalcParams &params, int hijriMonth = 0);

// True when the value is a real instant (not NaN) -- exposed for the tests.
bool isReal(double value);

// A Gregorian year of days built from the calculation, in the same shape as a
// provider year (`parseYear` returns the same `Year`): every day's six
// instants in `zone`, its Umm al-Qura Hijri date and the local clocks. The
// attribution is left empty -- nothing in it came from the provider. What the
// Service's local source publishes comes from here.
Year yearFromCalculation(int year, double latitude, double longitude, const QTimeZone &zone,
                         const CalcParams &params, const QString &methodId,
                         const QString &methodName = QString());

} // namespace islamic
