#pragma once

#include <QByteArray>
#include <QDate>
#include <QFile>
#include <QTime>

#include "Types.h"
#include "Year.h"

namespace test {

inline QByteArray fixture(const QString &name)
{
    QFile file(QStringLiteral(FIXTURES_DIR "/") + name);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return file.readAll();
}

// A day with UTC instants at the given wall clocks, so the countdown tests can
// do their arithmetic without a time zone in the way.
inline islamic::Day makeDay(const QDate &date, int hy, int hm, int hd,
                            QTime fajr, QTime sunrise, QTime dhuhr, QTime asr,
                            QTime maghrib, QTime isha)
{
    islamic::Day day;
    day.date = date;
    day.hijri = { hy, hm, hd };
    const QTime times[6] = { fajr, sunrise, dhuhr, asr, maghrib, isha };
    for (int i = 0; i < islamic::kPrayerCount; ++i) {
        day.prayers.at(i).local = times[i];
        day.prayers.at(i).utc = QDateTime(date, times[i], Qt::UTC);
    }
    return day;
}

} // namespace test
