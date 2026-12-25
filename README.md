# islamic-times

A small Qt 6 (C++17) library that answers one question well: **what are
today's prayer times, and what is coming next** -- worldwide, from
[Iqamah](https://iqamah.org) (`api.iqamah.net`), with no API key.

- Six daily times (fajr, sunrise, dhuhr, asr, maghrib, isha) and the UTC
  instant of each, from the provider -- plus the same calculation in C++ for
  offline use: `calculate()` reproduces the provider's own times to the minute
  (26 142 values checked, `COMPARE.md`), with all 27 methods, the
  high-latitude rules, the Moonsighting seasonal twilight and the Umm al-Qura
  Hijri calendar.
- The Hijri date the provider publishes for each day, and the Islamic dates a
  household counts down to (Ramadan, the last ten nights, Laylat al-Qadr,
  Eid al-Fitr, Arafah, Eid al-Adha, Ashura, Mawlid, the Hijri new year).
- A countdown state: the next adhan, an "in prayer" window after it, Jumuah
  replacing Dhuhr on Friday, Ramadan day/imsak/iftar/progress.
- A disk cache of the year files (the provider asks callers to cache them)
  and a background refresh.
- One `QVariantMap` per second that a QML tile can read -- the map is built by
  a pure function, so it is tested without a clock, a network or a GUI.

## Use

```cmake
add_subdirectory(islamic-times)
target_link_libraries(myapp PRIVATE islamic-times)
```

```cpp
islamic::Service *times = new islamic::Service(&app);
times->setUserAgent(QStringLiteral("MyApp/1.0 (me@example.org)"));
QObject::connect(times, &islamic::Service::dayChanged, &app, [&](const QVariant &day) {
    engine.rootContext()->setContextProperty(QStringLiteral("dayData"), day);
});
times->setLocation(34.85261, 9.14391);
```

The map per second looks like this (keys are stable; see `src/Map.cpp`):

```json
{
  "date": "2026-12-25",
  "hijri": { "year": 1448, "month": 7, "day": 16 },
  "method": "tn_ministry",
  "credit": { "text": "Prayer times by Iqamah", "url": "https://iqamah.org" },
  "prayers": [
    { "key": "fajr", "time": "05:58", "state": "passed" },
    { "key": "sunrise", "time": "07:29", "state": "passed" },
    { "key": "dhuhr", "time": "12:30", "state": "passed" },
    { "key": "asr", "time": "15:00", "state": "passed" },
    { "key": "maghrib", "time": "17:21", "state": "passed" },
    { "key": "isha", "time": "18:49", "state": "later" }
  ],
  "next": { "key": "isha", "at": "18:49", "seconds": 81, "state": "waitingAdhan", "jumua": false },
  "event": { "current": "mawlid", "currentDaysAgo": 122, "next": "ramadan", "nextDays": 45, "nextDate": "2027-02-08" },
  "ramadan": { "active": false, "daysToStart": 45, "startDate": "2027-02-08" },
  "jumuah": { "isToday": true, "daysAway": 0, "time": "12:30", "seconds": 3600 }
}
```

`state` is `waitingAdhan`, `inPrayer` or `idle`; a row's state is `later`,
`passed`, `inPrayer` or `absent` (the provider published no time).

## Terms of the data

Azaan times from `api.iqamah.net` are free for personal, masjid, non-profit,
community and educational projects, keyless. Commercial use needs prior
written permission from the provider (api@iqamah.org), and **the credit
"Prayer times by Iqamah" linked to iqamah.org must be shown directly beside
the timetable** -- the map carries it in `credit` for that reason.

The library does not use the provider's mosque/iqama endpoints: they now
require an API key and are closed to consumer prayer apps (see
`DECISIONS.md`, D-2).

## Build and test

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.9/gcc_64
cmake --build build
ctest --test-dir build --output-on-failure      # 9 suites
./build/tools/islamic-probe 34.85261 9.14391    # print today's map as JSON
./build/tools/islamic-calc --fixture tests/fixtures/year_2026.json
./build/tools/islamic-calc 34.85 9.14 2026-12-25 2026-12-25 tn_ministry
```

Fixtures under `tests/fixtures/` are real payloads of `api.iqamah.net`
captured on 2026-12-25: Sidi Ali Ben Aoun (34.85, 9.14), Makkah, London,
Tromso, Karachi, Tehran, Oslo, Chicago, Auckland, and one month of every
method. `COMPARE.md` lists them and what they were checked against.

## The calculation, in the library

```cpp
#include "Calc.h"
#include "Methods.h"
#include "Hijri.h"

// The parameters of a country's usual method (TN -> tn_ministry, SA ->
// umm_al_qura, GB -> moonsighting, DE -> MWL/Isha 16.5, unknown -> MWL).
const islamic::CalcParams p = islamic::paramsForCountry(QStringLiteral("TN"));
const islamic::CalcTimes t = islamic::calculate(QDate(2026, 12, 25), 34.85, 9.14, p, 7);
// t.utc[Fajr..Isha]: UTC instants; invalid QDateTime = a time that cannot
// occur that day (polar day or night), as the provider's payload leaves it null.

islamic::HijriDate h = islamic::hijriForDate(QDate(2026, 12, 25)); // 1448-07-16
```

- `paramsForMethod(id, country, region)` for a named method (its own Asr when
  it carries one, else the country's); `paramsForCountry(country, region)`
  for a place (`region` = ISO 3166-2, e.g. `TA` for Tatarstan).
- `yearFromCalculation(...)` builds a `Year` (same shape as `parseYear`) from
  the calculation; `Service::setSource("local")` + `setCountry("TN")` makes
  the service publish days from it with no network and no cache.
- `calcMethods()` lists the 27 method definitions in code;
  `calcMethod(id)` finds one.
- The calculation is a transcription of batoulapps/adhan (MIT). Its rule for
  a method the table lacks: `paramsForMethod` falls back to the country.

## Documents

- `ARCHITECTURE.md` -- the shape and the data flow
- `DECISIONS.md` -- what was chosen and why, with the alternatives
- `FEATURES.md` -- what the library answers
