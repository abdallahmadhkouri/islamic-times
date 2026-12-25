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
| `Calc.h/.cpp` | `CalcParams`, `HighLatitudeRule`, `calculate()` -- the adhan astronomy (transcribed, MIT), minute rounding, minute adjustments, the three high-latitude rules, Moonsighting seasonal twilight, Tehran's Maghrib angle, Singapore's rounding-up |
| `Methods.h/.cpp` | the 27 methods of the provider's methods list as `CalcParams`, the country defaults, the region overrides |
| `Hijri.h/.cpp`, `HijriData.inc` | Umm al-Qura Gregorian<->Hijri, 1365-1500 AH (the month table generated from hijridate, MIT) |
| `tools/calc.cpp` | `islamic-calc`: the calculation from the command line, and `--fixture` / `--matrix` verification against a payload |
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

- **Source `local`** (`setSource("local")`): `setLocation` builds the current
  and following year from `yearFromCalculation` instead of reading a cache or
  fetching: `setCountry` picks the method (`paramsForCountry`), `setTimeZone`
  the clock (the system's when empty). No network, no cache, no credit line.
  Measured on ci-vm (x86_64, release, best of 20): `setLocation` to a filled
  day map 4.3 ms, against 12.9 ms for the provider path from a warm cache
  (`islamic-calc --bench`).

## The local calculation (second source, same shape)

`Calc` is pure arithmetic with no network and no state: it takes a date, a
latitude and a longitude, a `CalcParams` (angles, Isha interval, adjustments,
Asr shadow length, high-latitude rule) and returns six UTC instants -- the
same units as `Year`'s `Day`. `Methods` holds the provider's 27 methods and
its country/region defaults; `Hijri` is the Umm al-Qura calendar. `COMPARE.md`
records the verification: 26 142 values of the provider's own payloads
recomputed to the minute (0 differ), the Hijri date on 2 710 days, and the
expected differences with Aladhan and with the INM table.

`islamic-calc --fixture <payload.json>` and `--matrix <methods.json>` are the
same checks from the command line.

## What the library deliberately does not do

- No QML types, no widgets, no Arabic, no colours. Tiles live in the
  `widgets` repository and consume `dayData`.
- The provider is the source the Service publishes; the local calculation is
  the second source (a `Calc` day can be turned into a `Day` of the same
  shape when the network is gone or the provider changes -- the service does
  not switch to it by itself yet).
- No mosque iqama layer (see `DECISIONS.md` D-2).
