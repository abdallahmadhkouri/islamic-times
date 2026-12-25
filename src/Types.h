#pragma once

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QTime>
#include <QVector>

#include <array>

namespace islamic {

// The six rows the provider publishes for a day. Sunrise is not a prayer --
// it is the row that closes Fajr -- but it is carried, in order, with the five.
enum class PrayerKey { Fajr, Sunrise, Dhuhr, Asr, Maghrib, Isha };
inline constexpr int kPrayerCount = 6;

QString prayerKeyId(PrayerKey key);              // "fajr" ... "isha"
QVector<PrayerKey> prayerKeys();
bool isPrayer(PrayerKey key);                    // false for Sunrise

struct HijriDate {
    int year = 0;
    int month = 0;
    int day = 0;
    bool isValid() const { return year > 0 && month >= 1 && month <= 12 && day >= 1 && day <= 30; }
    bool operator==(const HijriDate &other) const
    { return year == other.year && month == other.month && day == other.day; }
    bool operator!=(const HijriDate &other) const { return !(*this == other); }
};

// One prayer on one day. `local` is the wall-clock time the provider prints,
// `utc` is the same instant in UTC and is what every comparison uses -- it
// keeps the countdown right whatever time zone the device is set to.
// `dayOffset` is non-zero only where a prayer falls after midnight of the named
// day (an Isha at 01:10 above the polar circle).
struct PrayerTime {
    QTime local;
    QDateTime utc;
    int dayOffset = 0;
    bool isValid() const { return local.isValid(); }
};

// The calculation the provider used for the year (kept for display and for
// consumers that want to explain "how these times were worked out").
struct Method {
    QString id;
    QString name;
    QString asr;
    QString highlat;
    double fajrAngle = -1.0;
    double ishaAngle = -1.0;
    int fajrMinutes = -1;
    int ishaMinutes = -1;
};

struct Day {
    QDate date;
    HijriDate hijri;
    std::array<PrayerTime, kPrayerCount> prayers;
    bool isValid() const { return date.isValid(); }
    const PrayerTime &prayer(PrayerKey key) const { return prayers.at(static_cast<int>(key)); }
    PrayerTime &prayer(PrayerKey key) { return prayers.at(static_cast<int>(key)); }
};

} // namespace islamic
