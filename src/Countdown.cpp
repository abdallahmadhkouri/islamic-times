#include "Countdown.h"

namespace islamic {

namespace {

QDateTime instant(const Day &day, const PrayerTime &time)
{
    if (time.utc.isValid())
        return time.utc;
    if (!time.local.isValid())
        return {};
    // Best effort for a payload without utc: the wall clock on the named day.
    return QDateTime(day.date.addDays(time.dayOffset), time.local).toUTC();
}

} // namespace

NextPrayer nextPrayer(const Day &today, const Day *tomorrow, const QDateTime &nowUtc,
                      int inPrayerMinutes)
{
    NextPrayer out;
    if (!today.isValid())
        return out;

    const QVector<PrayerKey> keys { PrayerKey::Fajr, PrayerKey::Dhuhr, PrayerKey::Asr,
                                    PrayerKey::Maghrib, PrayerKey::Isha };
    // The most recent prayer still inside its window, if any.
    bool haveWindow = false;
    NextPrayer window;

    for (PrayerKey key : keys) {
        const QDateTime at = instant(today, today.prayer(key));
        if (!at.isValid())
            continue;
        if (at > nowUtc) {
            if (haveWindow)
                return window;   // still inside the previous prayer's window
            out.state = NextState::WaitingAdhan;
            out.key = key;
            out.target = at;
            out.seconds = static_cast<int>(nowUtc.secsTo(at));
            out.jumua = today.date.dayOfWeek() == 5 && key == PrayerKey::Dhuhr;
            return out;
        }
        if (nowUtc < at.addSecs(static_cast<qint64>(inPrayerMinutes) * 60)) {
            haveWindow = true;
            window.state = NextState::InPrayer;
            window.key = key;
            window.target = at;
            window.seconds = static_cast<int>(at.secsTo(nowUtc));
            window.jumua = today.date.dayOfWeek() == 5 && key == PrayerKey::Dhuhr;
        }
    }
    if (haveWindow)
        return window;

    if (tomorrow && tomorrow->isValid()) {
        const PrayerTime &fajr = tomorrow->prayer(PrayerKey::Fajr);
        const QDateTime at = instant(*tomorrow, fajr);
        if (at.isValid()) {
            out.state = NextState::WaitingAdhan;
            out.key = PrayerKey::Fajr;
            out.target = at;
            out.seconds = static_cast<int>(nowUtc.secsTo(at));
            return out;
        }
    }
    return out;   // Idle: no day data to point at
}

QString rowState(const Day &today, PrayerKey key, const QDateTime &nowUtc, int inPrayerMinutes)
{
    const PrayerTime &time = today.prayer(key);
    if (!today.isValid() || !time.isValid())
        return QStringLiteral("absent");
    const QDateTime at = instant(today, time);
    if (!at.isValid())
        return QStringLiteral("absent");
    if (at > nowUtc)
        return QStringLiteral("later");
    if (isPrayer(key) && nowUtc < at.addSecs(static_cast<qint64>(inPrayerMinutes) * 60))
        return QStringLiteral("inPrayer");
    return QStringLiteral("passed");
}

} // namespace islamic
