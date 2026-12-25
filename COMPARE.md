# What the local calculation was checked against

The calculation (`src/Calc.cpp`) is a transcription of the adhan library
(batoulapps/adhan, MIT: the Java v1.2.1 sources for the astronomy and the
rounding rules). Its results are checked, value by value, against what the
provider serves today and against two independent prayer-time APIs on the
Internet. Every comparison below was run on **2026-12-25**.

"Value" = one clock (Fajr, Sunrise, Dhuhr, Asr, Maghrib or Isha) on one day,
compared as the local `HH:MM` the provider prints (an impossible time counts
as `null` on both sides).

## 1. The provider itself: 26 142 values, 0 differ

`islamic-calc --fixture <file>` recomputes a stored payload from its own
coordinates, method and day list; `--matrix <file>` does the same for one
month of every method against *our* method table (`paramsForMethod`).

| Payload (in `tests/fixtures/`) | What it covers | Values | Differ |
|---|---|---|---|
| `year_2026.json`, `year_2027.json` | Tunisia, `tn_ministry`, two whole years | 4 380 | 0 |
| `year_makkah_umm_alqura_2027.json` | Umm al-Qura, Isha 90 min / 120 in Ramadan | 2 190 | 0 |
| `year_london_moonsighting_2027.json` | Moonsighting Committee seasonal twilight, hanafi Asr, British DST | 2 190 | 0 |
| `year_tromso_2027.json` | the polar year: midnight sun, polar night, every transition | 2 190 | 0 |
| `year_tehran_2026.json` | Tehran, Maghrib at 4.5 degrees, UTC+3:30 | 2 190 | 0 |
| `year_karachi_hanafi_2026.json` | hanafi Asr, UTC+5 | 2 190 | 0 |
| `year_oslo_midsummer.json`, `year_tromso_polar.json` | 5 hand-picked extreme days | 30 | 0 |
| `month_mwl_2026-06.json` | MWL at Tunis | 180 | 0 |
| `month_tromso_seventh_2027-06.json`, `month_tromso_twilight_2027-06.json` | the other two high-latitude rules at Tromso in June | 360 | 0 |
| `month_chicago_isna_2026-06.json` | ISNA, UTC-5 | 180 | 0 |
| `month_auckland_mwl_2026-06.json` | MWL, UTC+12 across the date line | 180 | 0 |
| `methods_matrix_2026.json` | all 27 methods x June + December 2026 at Tunis | 9 882 | 0 |

The matrix also checks the method table: the 54 method blocks the provider
returns equal our `Methods.cpp` row for row (angles, intervals, adjustments,
Asr, high-latitude rule): 54 of 54.

How the payloads were fetched (note `-L`: the API answers coordinates rounded
to two decimals with a 301 first):

```sh
curl -L 'https://api.iqamah.net/v1/times/69.65,18.96/2027.json?method=mwl'
curl -L 'https://api.iqamah.net/v1/times/51.5074,-0.1278/2027.json?method=moonsighting'
curl -L 'https://api.iqamah.net/v1/times/21.4225,39.8262/2027.json?method=umm_al_qura'
curl -L 'https://api.iqamah.net/v1/times/35.6892,51.3890/2026.json?method=tehran'
curl -L 'https://api.iqamah.net/v1/times/24.8607,67.0011/2026.json?method=karachi&asr=hanafi'
curl -L 'https://api.iqamah.net/v1/times/69.65,18.96/2027-06.json?method=mwl&highlat=seventh_of_the_night'
curl -L 'https://api.iqamah.net/v1/times/69.65,18.96/2027-06.json?method=mwl&highlat=twilight_angle'
curl -L 'https://api.iqamah.net/v1/times/34.85,9.14/2026-06.json?method=mwl'
curl -L 'https://api.iqamah.net/v1/times/41.8781,-87.6298/2026-06.json?method=isna'
curl -L 'https://api.iqamah.net/v1/times/-36.8485,174.7633/2026-06.json?method=mwl'
```

The matrix was assembled from `GET /v1/times/34.85,9.14/2026-06.json?method=<id>`
and `.../2026-12.json?method=<id>` for each of the 27 ids in
`GET https://api.iqamah.net/v1/methods.json`.

### The Hijri date

`tst_hijri` compares the Umm al-Qura conversion with every dated day of the
payloads (2 710 days, all equal) and round-trips every day of the table
(48 195 days, 1365 AH through 1500 AH -- 5 Dec 1945 to 16 Nov 2077).

## 2. Aladhan (api.aladhan.com): the independent engine

Aladhan is a different engine (a PHP port of PrayTimes) with its own method
definitions; it is not the reference, the provider is. It is compared to see
that no number is wildly different and that every difference has a cause.

One point of comparison: Tunis (34.85, 9.14), every day of 2026, 16
methods mapped by name/parameters to an Aladhan method
(`GET /v1/calendar/2026?latitude=34.85&longitude=9.14&method=<n>`).
Diff = ours minus Aladhan, in minutes.

| Ours | Aladhan | Exact | Worst | What the differences are |
|---|---|---|---|---|
| mwl | 3 Muslim World League | 1 452 / 2 190 | 2 | our MWL carries Dhuhr +1 (the provider's copy; Aladhan's has none): Dhuhr +1 on 363 days |
| isna | 2 ISNA | 1 455 / 2 190 | 2 | same Dhuhr +1 |
| egyptian | 5 Egypt | 1 452 / 2 190 | 2 | same Dhuhr +1 |
| karachi | 1 Karachi | 1 435 / 2 190 | 2 | same Dhuhr +1 |
| umm_al_qura | 4 Makkah | 1 844 / 2 190 | 2 | rest is the Asr spread (below) and rounding edges |
| tehran | 7 Tehran | 1 838 / 2 190 | 2 | same |
| kuwait | 9 Kuwait | 1 815 / 2 190 | 2 | same |
| qatar | 10 Qatar | 1 840 / 2 190 | 2 | same |
| turkey | 13 Diyanet | 1 815 / 2 190 | 2 | Aladhan's Diyanet carries the same style of adjustments: agrees |
| habous | 21 Morocco | 1 166 / 2 190 | 4 | our habous adjustments (sunrise -3, dhuhr +5, asr +1, maghrib +4) |
| dz_marw | 19 Algeria | 135 / 2 190 | 5 | our dz_marw adjustments (all +1, maghrib +4) |
| kemenag | 20 Kemenag | 0 / 2 190 | 5 | our kemenag adjustments (fajr +2, sunrise -3, dhuhr +4, asr +3, maghrib +3, isha +3) |
| dubai | 16 Dubai | 1 394 / 2 190 | 5 | our dubai adjustments (sunrise -3, dhuhr/asr/maghrib +3) |
| singapore | 11 Singapore | 766 / 2 190 | 3 | ours rounds UP (ihtiyat); Aladhan rounds to the nearest: ours +1 on about half the values |
| moonsighting | 15 Moonsighting | 756 / 2 190 | 6 | different seasonal twilight formulas: up to 6 minutes |
| tn_ministry | 18 Tunisia | 1 080 / 2 190 | 8 | our Dhuhr +7 and Maghrib +3 (the ministry's own adjustments; Aladhan's Tunisia has none) |

Two systematic effects explain most non-zero rows:

- **Dhuhr / Maghrib / sunrise adjustments**: our methods carry the minute
  adjustments the provider publishes per method (e.g. `tn_ministry` Dhuhr +7
  and Maghrib +3, `kemenag` ihtiyat). Aladhan's definitions of the same name
  do not carry them. Where both definitions have the same adjustments
  (MWL with Dhuhr +1 skipped: Fajr, Sunrise, Maghrib and Isha agree to 0 on
  ~97 % of the days and +-1 on the rest), the engines agree.
- **Asr**: every method shows the same spread of -2..+2 minutes between the
  two engines (e.g. MWL: -2:43, -1:109, 0:61, +1:114, +2:38). It is one
  difference in the Asr hour-angle arithmetic/rounding between the adhan
  library and PraxTimes' implementation, the same for all methods.

## 3. Mihrab (mihrab-api.elghamri.se): the INM printed timetable

Mihrab serves the *printed* tables of national authorities; for Tunisia that
is the Institut National de la Meteorologie (INM), and it has a certified
entry for Sidi Ali Ben Aoun itself (`tunisia:509`, certified 2025-01-01 to
2027-12-31, 258 places in the country).

Whole 2026, Sidi Ali Ben Aoun, our `tn_ministry` against the INM table
(2 190 values):

| Prayer | Ours minus INM |
|---|---|
| Fajr | +3 .. +5 |
| Sunrise | +3 .. +4 |
| Dhuhr | -1 .. +1 (322 of 365 days equal) |
| Asr | -2 .. +2 (same spread as every engine's Asr) |
| Maghrib | -3 .. -2 |
| Isha | -5 .. -3 |

That is not an arithmetic disagreement: it is two authorities' methods. Our
`tn_ministry` is the provider's method (18/18 degrees, Dhuhr +7, Maghrib +3,
fitted to the Ministry of Religious Affairs' timetable); the INM prints its
own table with its own rules (elevation allowance per place, its own
equation-of-time series, and from 1 January 2027 a change of solar
ephemeris). The provider's method is the reference this library follows
because it is what the provider serves and what the launcher already shows.

## Reproducing

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/srv/qt/6.12.1/gcc_64   # Qt 6.5+ suffices
cmake --build build -j4
ctest --test-dir build --output-on-failure                      # 9 suites
./build/tools/islamic-calc --fixture tests/fixtures/year_2026.json
./build/tools/islamic-calc --matrix  tests/fixtures/methods_matrix_2026.json
./build/tools/islamic-calc 34.85 9.14 2026-12-25 2026-12-25 tn_ministry - - Africa/Tunis
```
