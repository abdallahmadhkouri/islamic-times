#pragma once

#include "Types.h"

namespace islamic {

// The dates a Muslim household counts down to, by Hijri month/day. The
// provider's per-day hijri is the authority -- nothing here calculates a
// calendar, it only matches the Hijri dates the payload already carries.
struct EventDef {
    QString id;
    int month;
    int day;
};
const QVector<EventDef> &eventDefs();

struct EventsAround {
    bool hasCurrent = false;
    QString currentId;
    QDate currentDate;
    int currentDaysAgo = 0;
    bool hasNext = false;
    QString nextId;
    QDate nextDate;
    int nextDaysAway = 0;
};

// `span` must be a date-sorted run of days covering at least from today to a
// year ahead (the service concatenates the current and following year files).
EventsAround aroundEvents(const QDate &today, const QVector<Day> &span);

struct RamadanInfo {
    bool active = false;
    int day = 0;            // 1..30 while Ramadan is on
    QTime imsak;            // today's Fajr (the provider's wall clock)
    QTime iftar;            // today's Maghrib
    int toIftar = -1;       // seconds, active only
    int toImsak = -1;       // seconds to tomorrow's Fajr, active only
    double progress = 0.0;  // 0..1 through the fasting day
    int daysToStart = -1;   // when not in Ramadan: days until 1 Ramadan
    QDate startDate;
};
RamadanInfo ramadanInfo(const QDate &today, const QVector<Day> &span, const QDateTime &nowUtc);

struct JumuahInfo {
    bool isToday = false;
    int daysAway = 0;       // 0..6
    QTime time;             // the Dhuhr adhan on that Friday
    int seconds = -1;       // to it, when it is today (0 once passed)
};
JumuahInfo jumuahInfo(const QDate &today, const QVector<Day> &span, const QDateTime &nowUtc);

} // namespace islamic
