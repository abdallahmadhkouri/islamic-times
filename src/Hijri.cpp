#include "Hijri.h"

#include "HijriData.inc"

#include <algorithm>

namespace islamic {

namespace {

// Months before the table: 1342 years of twelve months.
constexpr long long kHijriOffset = 1364LL * 12LL;

// The table is built for the "reduced" Julian day the hijridate project
// counts in: the Julian day number (midnight) minus 2400000.
constexpr long long kRjdOffset = 2400000LL;

} // namespace

HijriDate hijriForDate(const QDate &date)
{
    if (!date.isValid())
        return {};
    const long long rjd = date.toJulianDay() - kRjdOffset;
    if (rjd < hijri_data::kMonthStarts[0] || rjd >= hijri_data::kMonthStarts[hijri_data::kMonthCount - 1])
        return {};

    const int index = static_cast<int>(
        std::upper_bound(hijri_data::kMonthStarts,
                         hijri_data::kMonthStarts + hijri_data::kMonthCount, rjd)
        - hijri_data::kMonthStarts) - 1;

    const long long months = index + kHijriOffset;
    const long long years = months / 12;

    HijriDate out;
    out.year = static_cast<int>(years + 1);
    out.month = static_cast<int>(months - years * 12 + 1);
    out.day = static_cast<int>(rjd - hijri_data::kMonthStarts[index] + 1);
    return out;
}

QDate dateForHijri(const HijriDate &hijri)
{
    if (!hijri.isValid() || hijri.year < kHijriFirstYear || hijri.year > kHijriLastYear)
        return {};
    const int index = (hijri.year - kHijriFirstYear) * 12 + (hijri.month - 1);
    if (index < 0 || index + 1 >= hijri_data::kMonthCount)
        return {};
    const long long start = hijri_data::kMonthStarts[index];
    const long long next = hijri_data::kMonthStarts[index + 1];
    if (hijri.day < 1 || hijri.day > next - start)
        return {};
    return QDate::fromJulianDay(start + hijri.day - 1 + kRjdOffset);
}

} // namespace islamic
