#pragma once

#include "Types.h"

namespace islamic {

// One Gregorian year of the provider's times, as it comes from the year file.
struct Year {
    int year = 0;
    QVector<Day> days;
    Method method;
    QString timeZone;
    QString country;
    QString attributionText = QStringLiteral("Prayer times by Iqamah");
    QString attributionUrl = QStringLiteral("https://iqamah.org");
    bool ok = false;
    QString error;
};

// Parse the year JSON the provider documents. Never throws: on a payload it
// cannot use it returns a Year with ok=false and a human-readable error.
Year parseYear(const QByteArray &json, int year);

const Day *dayFor(const QVector<Day> &days, const QDate &date);
Day *dayFor(QVector<Day> &days, const QDate &date);

} // namespace islamic
