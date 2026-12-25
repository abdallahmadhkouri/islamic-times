#pragma once

#include "Types.h"

#include <QDate>

namespace islamic {

// The Umm al-Qura calendar -- the calendar the provider's per-day Hijri date
// follows (verified against its 2026 and 2027 payloads, 730 of 730 days).
// The month table covers 1365 AH (5 December 1945) through 1500 AH
// (16 November 2077); outside it both directions return an invalid result
// rather than a guess. The table's first years (1343-1364 AH) are left out:
// eight of their months run 28 or 31 days, which no Hijri month ever does.
constexpr int kHijriFirstYear = 1365;
constexpr int kHijriLastYear = 1500;

HijriDate hijriForDate(const QDate &date);      // invalid when out of the table
QDate dateForHijri(const HijriDate &hijri);     // invalid when out of the table

} // namespace islamic
