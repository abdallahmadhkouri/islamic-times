#include "Events.h"

#include "Year.h"

namespace islamic {

const QVector<EventDef> &eventDefs()
{
    static const QVector<EventDef> defs = {
        { QStringLiteral("new-year"), 1, 1 },     // 1 Muharram
        { QStringLiteral("ashura"), 1, 10 },      // 10 Muharram
        { QStringLiteral("mawlid"), 3, 12 },      // 12 Rabi' al-Awwal
        { QStringLiteral("ramadan"), 9, 1 },      // 1 Ramadan
        { QStringLiteral("lastten"), 9, 21 },     // 21 Ramadan -- the last ten nights
        { QStringLiteral("qadr"), 9, 27 },        // 27 Ramadan -- Laylat al-Qadr
        { QStringLiteral("fitr"), 10, 1 },        // 1 Shawwal
        { QStringLiteral("arafah"), 12, 9 },      // 9 Dhu al-Hijjah
        { QStringLiteral("adha"), 12, 10 },       // 10 Dhu al-Hijjah
    };
    return defs;
}

EventsAround aroundEvents(const QDate &today, const QVector<Day> &span)
{
    EventsAround out;
    if (!today.isValid())
        return out;

    for (const Day &day : span) {
        if (!day.date.isValid() || !day.hijri.isValid())
            continue;
        for (const EventDef &def : eventDefs()) {
            if (def.month != day.hijri.month || def.day != day.hijri.day)
                continue;
            if (day.date <= today) {
                if (!out.hasCurrent || day.date > out.currentDate) {
                    out.hasCurrent = true;
                    out.currentId = def.id;
                    out.currentDate = day.date;
                    out.currentDaysAgo = static_cast<int>(day.date.daysTo(today));
                }
            } else if (!out.hasNext || day.date < out.nextDate) {
                out.hasNext = true;
                out.nextId = def.id;
                out.nextDate = day.date;
                out.nextDaysAway = static_cast<int>(today.daysTo(day.date));
            }
        }
    }
    return out;
}

RamadanInfo ramadanInfo(const QDate &today, const QVector<Day> &span, const QDateTime &nowUtc)
{
    RamadanInfo info;
    const Day *todayDay = dayFor(span, today);
    if (!todayDay || !todayDay->isValid())
        return info;

    if (todayDay->hijri.isValid() && todayDay->hijri.month == 9) {
        info.active = true;
        info.day = todayDay->hijri.day;
        const PrayerTime &fajr = todayDay->prayer(PrayerKey::Fajr);
        const PrayerTime &maghrib = todayDay->prayer(PrayerKey::Maghrib);
        info.imsak = fajr.local;
        info.iftar = maghrib.local;
        if (fajr.utc.isValid() && maghrib.utc.isValid()) {
            const qint64 length = fajr.utc.secsTo(maghrib.utc);
            if (length > 0) {
                const qint64 elapsed = fajr.utc.secsTo(nowUtc);
                info.progress = qBound(0.0, static_cast<double>(elapsed) / static_cast<double>(length), 1.0);
            }
            info.toIftar = static_cast<int>(qMax<qint64>(0, nowUtc.secsTo(maghrib.utc)));
        }
        const Day *tomorrow = dayFor(span, today.addDays(1));
        if (tomorrow && tomorrow->prayer(PrayerKey::Fajr).utc.isValid())
            info.toImsak = static_cast<int>(qMax<qint64>(0, nowUtc.secsTo(tomorrow->prayer(PrayerKey::Fajr).utc)));
        return info;
    }

    for (const Day &day : span) {
        if (day.date <= today || !day.hijri.isValid())
            continue;
        if (day.hijri.month == 9 && day.hijri.day == 1) {
            info.daysToStart = static_cast<int>(today.daysTo(day.date));
            info.startDate = day.date;
            break;
        }
    }
    return info;
}

JumuahInfo jumuahInfo(const QDate &today, const QVector<Day> &span, const QDateTime &nowUtc)
{
    JumuahInfo info;
    if (!today.isValid())
        return info;
    const int weekday = today.dayOfWeek();               // 1 Monday .. 7 Sunday
    const int daysAway = (5 - weekday + 7) % 7;           // Friday == 5
    const QDate friday = today.addDays(daysAway);
    const Day *fridayDay = dayFor(span, friday);
    if (!fridayDay || !fridayDay->isValid())
        return info;

    info.daysAway = daysAway;
    info.isToday = daysAway == 0;
    const PrayerTime &dhuhr = fridayDay->prayer(PrayerKey::Dhuhr);
    info.time = dhuhr.local;
    if (info.isToday && dhuhr.utc.isValid() && nowUtc >= dhuhr.utc) {
        // Friday's Jumuah is over: point at next Friday.
        info.isToday = false;
        info.daysAway = 7;
        const Day *nextFriday = dayFor(span, friday.addDays(7));
        if (nextFriday && nextFriday->isValid() && nextFriday->prayer(PrayerKey::Dhuhr).isValid())
            info.time = nextFriday->prayer(PrayerKey::Dhuhr).local;
        return info;
    }
    if (info.isToday && dhuhr.utc.isValid())
        info.seconds = static_cast<int>(qMax<qint64>(0, nowUtc.secsTo(dhuhr.utc)));
    return info;
}

} // namespace islamic
