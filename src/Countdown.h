#pragma once

#include "Types.h"

namespace islamic {

enum class NextState { Idle, WaitingAdhan, InPrayer };

struct NextPrayer {
    NextState state = NextState::Idle;
    PrayerKey key = PrayerKey::Fajr;
    QDateTime target;   // the adhan instant (UTC)
    int seconds = 0;    // until it (WaitingAdhan) or since it (InPrayer)
    bool jumua = false; // today is Friday and the prayer is Dhuhr
};

// The prayer the home screen points at: the next adhan, or -- for
// `inPrayerMinutes` after one -- that prayer itself ("in prayer"), then the
// next. When the day runs out it points at tomorrow's Fajr; with no tomorrow
// loaded it reports Idle rather than guessing.
NextPrayer nextPrayer(const Day &today, const Day *tomorrow, const QDateTime &nowUtc,
                      int inPrayerMinutes = 20);

// Per-row state for the prayer list: "later", "passed", "inPrayer" or
// "absent" (the provider published no time for that row).
QString rowState(const Day &today, PrayerKey key, const QDateTime &nowUtc,
                 int inPrayerMinutes = 20);

} // namespace islamic
