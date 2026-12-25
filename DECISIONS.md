# Decisions

## D-1 -- One source: Iqamah's keyless azaan times

`GET https://api.iqamah.net/v1/times/{lat},{lon}/{year}.json` returns a whole
Gregorian year (~122 KB for 365 days): six times per day, the UTC instant of
each, the Hijri date, the method the country's authority uses (e.g.
`tn_ministry`: Fajr/Isha 18 degrees, Dhuhr +7 min, Maghrib +3 min), the
location's time zone, and the attribution.

Alternatives considered (measured 2026-12-25):

| Source | Keyless? | Verdict |
|---|---|---|
| iqamah times | yes | **chosen** |
| Aladhan | yes | calculated only; no Hijri per-day or authority method binding -> no gain |
| Mawaqit | no public API; official SDK says third-party use not authorized; the page no longer exposes its config blob | out |
| takbeertime.com | public read API | community/OSM times, numerous pending, no Hijri -> out |
| muslim.blue, islamic.app, mosques.world, Masjidbox, Salaah Times | mixed | no coverage around Sidi Ali Ben Aoun, or keyed, or one country -> out |

A year file never changes, so the provider asks for caching: once per
30 days per place is the refresh policy, and the cache is the first source
at startup.

## D-2 -- No mosque iqama layer in v1

The provider's mosque endpoints (`/v1/mosques/near`, `/v1/mosque/{id}`)
changed on 19 December 2026: they now require an API key (keyless access ends
18 January 2027), and consumer prayer/companion apps are not granted keys
without a written agreement. What they returned for Sidi Ali Ben Aoun was one
mosque (Al-Rahma, 580 m) with `has_source: false` -- no timetable to show
anyway. None of the keyless alternatives covers the town (islamic.app 0
within 20 km; takbeer 1 mosque at 9 km, schedule `pending`; muslim.blue 0).

So the times shown are the country/method times the provider calculates --
which is what the owner's own Iqamah app shows in that town -- and the
"adhan -> iqama" countdown has no second stage. An iqama layer can be added
later from a source that actually has the data; the map's shape leaves room
(`prayers[].state` today is later/passed/inPrayer/absent).

## D-3 -- Every comparison is UTC

Each prayer carries `utc` from the payload. Countdowns, the in-prayer window,
Jumuah and Ramadan progress compare against `QDateTime::currentDateTimeUtc()`
and the device's own time zone never enters the arithmetic; "today" is the
date in the payload's `location.tz`. (A TV box set to UTC then shows the
right countdown for Tunis.)

## D-4 -- The Hijri calendar is the provider's, per day

Event dates are found by scanning the loaded days for their Hijri
month/day -- no tabular calendar math (Qt's QCalendar of the tabular type is
one of several conventions; the provider publishes the country's). Because
the next Gregorian year is loaded too, a next event within ~12 months is
always found, including laylat al-qadr across the year end.

## D-5 -- The countdown state machine

`waitingAdhan` -> (adhan passes) -> `inPrayer` for 20 minutes -> the next
prayer; after Isha -> tomorrow's Fajr. Skips sunrise. On Friday Dhuhr is
Jumuah (`next.jumua = true` for both waiting and in-prayer states; the
jumuah block points at the next Friday's Dhuhr once Friday's Dhuhr has
passed). With no tomorrow loaded the state is `idle`, not a guess.

## D-6 -- Loading both years, 30-day refresh

The service loads the current and the following Gregorian year: `tomorrow`,
events up to a year ahead and New Year's Eve stop being special cases. A
year file is refetched when missing or older than 30 days, and when the
calendar year rolls over. `refresh()` forces.

## D-7 -- The credit is part of the data

The provider's terms (19 Dec 2026) require "Prayer times by Iqamah" linked to
iqamah.org directly beside the timetable. The year's `attribution` block is
carried into every map as `credit{text,url}`; tiles display it.

## D-8 -- A pure map builder

`buildDayMap` takes a `MapInput` and `nowUtc`, so the shape every tile reads
is tested with fixed days and fixed instants (`tst_map`, `tst_countdown`,
`tst_events`) -- no network, no clock, no GUI. `Service` adds the only
impure parts: files, sockets and a timer.

## D-9 -- The local calculation, a second source

The service's times come from the provider. Beside it the library now carries
the calculation itself (`src/Calc.cpp`, a C++ transcription of the adhan
library, MIT) with the provider's 27 method definitions (`Methods.cpp`) and
the Umm al-Qura Hijri calendar (`Hijri.cpp`), so the launcher can still show
the right times when the network or the provider's endpoint is gone (the
keyless endpoint closes on 18 January 2027).

Measured on 2026-12-25 (`COMPARE.md`): all 26 142 values of 14 stored
provider payloads and the 27-method matrix reproduced to the minute, 0
differ -- including the polar year (Tromso: a midnight-sun day with only Dhuhr
and Asr, a polar-night day with Fajr and Isha but no sunrise), Ramadan's 120
minute Isha for Umm al-Qura, the Moonsighting seasonal twilight, Tehran's 4.5
degree Maghrib, the three high-latitude rules and Singapore's rounding up;
the Umm al-Qura Hijri date on 2 710 payload days and on a 48 195 day round
trip.

Two deliberate differences from the Java v1 sources: an impossible time is
left invalid on its own (the provider prints partial days near the poles
instead of an empty day), and the Singapore method rounds the minute up
(ihtiyat) on the true instant, not on the truncated seconds -- both measured
against the payloads.

The Hijri table starts at 1365 AH (1945): the table's first years (1343-1364)
carry eight months of 28 or 31 days, which no Hijri month ever does.

The Service can be put on it with `setSource("local")` (+ `setCountry`,
`setTimeZone`): it then builds the current and the following year from
`yearFromCalculation` at `setLocation`, synchronously -- no cache read, no
cache write, no fetch, and the credit line is empty (nothing is the
provider's). Measured on ci-vm (x86_64, release, best of 20 runs,
`islamic-calc --bench`): `setLocation` to a filled day map 4.3 ms with the
local source against 12.9 ms from a warm cache through the provider path;
`yearFromCalculation` 2.1 ms a year, `calculate()` 1.3 ms for 365 days,
`parseYear` 6.3 ms a payload (two of them are what the provider path reads).
