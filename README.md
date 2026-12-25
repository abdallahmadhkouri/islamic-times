# islamic-times

A small Qt 6 (C++17) library that answers one question well: **what are
today's prayer times, and what is coming next** -- worldwide, from
[Iqamah](https://iqamah.org) (`api.iqamah.net`), with no API key.

- Six daily times (fajr, sunrise, dhuhr, asr, maghrib, isha) and the UTC
  instant of each, straight from the provider -- nothing is calculated here.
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
ctest --test-dir build --output-on-failure   # 6 suites, 30 cases
./build/tools/islamic-probe 34.85261 9.14391 # print today's map as JSON
```

Fixtures under `tests/fixtures/` are real year payloads captured on
2026-12-25 for Sidi Ali Ben Aoun (34.85, 9.14).

## Documents

- `ARCHITECTURE.md` -- the shape and the data flow
- `DECISIONS.md` -- what was chosen and why, with the alternatives
- `FEATURES.md` -- what the library answers
