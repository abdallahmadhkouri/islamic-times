# Architecture

```
                 cache (one file per place + year)
                 ~/.local/share/<app>/islamic-times/
                        │ read once at setLocation (sync)
                        │ write from the worker
                        ▼
  api.iqamah.net ──▶ Loader (worker thread)
  /v1/times/{lat},{lon}/{year}.json   │
                                       ▼
                             Year (parseYear)  ──▶  m_years[this, next]
                                       │
                                       ▼
                               m_span: days, date-sorted
                ┌──────────────┬───────┴────────┬──────────────┐
                ▼              ▼                ▼              ▼
         aroundEvents     ramadanInfo      jumuahInfo     nextPrayer
                └──────────────┴───────┬────────┴──────────────┘
                                       ▼
                               buildDayMap(input, now)
                                       │  once a second (tick)
                                       ▼
                               dayChanged(QVariant map)
```

## Files

| File | What it is |
|---|---|
| `Types.h/.cpp` | `PrayerKey`, `HijriDate`, `PrayerTime`, `Method`, `Day` |
| `Year.h/.cpp` | `Year` and `parseYear`: JSON -> `QVector<Day>` + method + credit + tz |
| `Cache.h/.cpp` | year-file cache: `year_2027_lat34.85_lon9.14.json`, atomic `QSaveFile` writes |
| `Events.h/.cpp` | event table; `aroundEvents`, `ramadanInfo`, `jumuahInfo` (all pure) |
| `Countdown.h/.cpp` | `nextPrayer`, `rowState` (pure, UTC instants) |
| `Map.h/.cpp` | `MapInput`, `buildDayMap` (pure) |
| `Downloader.h/.cpp` | one blocking HTTPS GET, redirects followed, timeout bounded |
| `Service.h/.cpp` | the QObject: location, cache load, worker refresh, 1 s tick |
| `tools/probe.cpp` | `islamic-probe <lat> <lon>` prints today's map |

## Service behaviour

- `setLocation(lat, lon)` validates the pair (rejects null island and
  non-numbers), reads any cached years synchronously, publishes what it has
  at once, then asks for a network refresh in `QThreadPool` when a year is
  missing or older than 30 days (`kRefreshSeconds`).
- Two year files are held: the current Gregorian year and the next one. That
  is what makes `tomorrow` (for the after-Isha countdown), a next event up to
  a year ahead, and 1 January all work without special cases.
- Every second `publish()` rebuilds the map for "now", and emits only when it
  changed. `today` is the date in the payload's time zone (`location.tz`),
  not the device's.
- At midnight the date changes -> `publish()` sees a new day in `m_span`; at a
  year boundary `maybeFetch()` brings the new year file in.
- A fetch carries a generation number: results from an older place or a
  superseded request are dropped. A worker holds a `QPointer<Service>` and
  does nothing if the service is gone.
- No network and no cache -> `dayChanged(QVariant())` (empty map). Tiles show
  their placeholder; nothing is guessed or calculated locally.

## What the library deliberately does not do

- No QML types, no widgets, no Arabic, no colours. Tiles live in the
  `widgets` repository and consume `dayData`.
- No adhan calculation of its own, no Hijri calendar arithmetic: every number
  is the provider's.
- No mosque iqama layer (see `DECISIONS.md` D-2).
