# Features

| Question a consumer asks | API |
|---|---|
| What are today's six times? | `Service::day()` -> `prayers[]` |
| Which prayer is next, and in how many seconds? | `next{key,at,seconds,state}` |
| Is a prayer being prayed right now? | `next.state == "inPrayer"`, `prayers[].state` |
| Is today Friday? When is Jumuah? | `jumuah{isToday,daysAway,time,seconds}` / `next.jumua` |
| What Hijri date is it? | `hijri{year,month,day}` |
| What is the next Islamic date? What was the last? | `event{next,nextDays,current,currentDaysAgo}` |
| Is it Ramadan? What day? When is imsak/iftar? | `ramadan{active,day,imsak,iftar,toIftar,toImsak,progress}` |
| How long until Ramadan? | `ramadan{daysToStart,startDate}` |
| How was this calculated? | `method` (e.g. `tn_ministry`) |
| Where must the credit go? | `credit{text,url}` |
| Works offline? | cache-first; year files persist on disk |

## The local calculation

| Question a consumer asks | API |
|---|---|
| The six times of a date at a place, without a network | `calculate(date, lat, lon, params, hijriMonth)` -> `CalcTimes::utc[6]` |
| The parameters of a named method | `paramsForMethod("tn_ministry")` / `calcMethod(id)->params` |
| The usual method of a country and its Asr | `paramsForCountry("TN")`, `defaultMethodId("TN")` |
| All 27 methods | `calcMethods()` |
| Which Hijri date is a Gregorian date (Umm al-Qura) | `hijriForDate(QDate)` / `dateForHijri(HijriDate)` |
| Check a payload against the calculation | `islamic-calc --fixture tests/fixtures/year_2026.json` |
