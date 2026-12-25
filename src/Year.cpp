#include "Year.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QTimeZone>

namespace islamic {

namespace {

QTime parseClock(const QJsonValue &value)
{
    if (value.isObject()) {
        const QJsonObject object = value.toObject();
        QTime t = parseClock(object.value(QStringLiteral("time")));
        if (t.isValid())
            return t;
        return parseClock(object.value(QStringLiteral("text")));
    }
    if (!value.isString())
        return {};
    const QString text = value.toString().trimmed();
    if (text.isEmpty())
        return {};
    QTime t = QTime::fromString(text, QStringLiteral("HH:mm"));
    if (t.isValid())
        return t;
    t = QTime::fromString(text, QStringLiteral("H:mm"));
    if (t.isValid())
        return t;
    return QTime::fromString(text, QStringLiteral("hh:mm AP"));
}

HijriDate parseHijri(const QJsonValue &value)
{
    HijriDate hijri;
    if (!value.isString())
        return hijri;
    const QStringList parts = value.toString().trimmed().split(QLatin1Char('-'));
    if (parts.size() != 3)
        return {};
    hijri.year = parts.at(0).toInt();
    hijri.month = parts.at(1).toInt();
    hijri.day = parts.at(2).toInt();
    if (!hijri.isValid())
        return HijriDate{};
    return hijri;
}

QDateTime parseUtc(const QJsonValue &value)
{
    if (!value.isString())
        return {};
    QDateTime stamp = QDateTime::fromString(value.toString().trimmed(), Qt::ISODate);
    if (!stamp.isValid())
        return {};
    if (stamp.timeSpec() != Qt::UTC)
        stamp = stamp.toUTC();
    return stamp;
}

void readAngleOrMinutes(const QJsonValue &value, double *angle, int *minutes)
{
    if (value.isDouble()) {
        *angle = value.toDouble();
        return;
    }
    if (!value.isString())
        return;
    const QString text = value.toString().trimmed().toLower();
    if (text.endsWith(QLatin1String("min"))) {
        *minutes = text.split(QLatin1Char(' ')).first().toInt();
        return;
    }
    bool ok = false;
    const double degrees = text.toDouble(&ok);
    if (ok)
        *angle = degrees;
}

} // namespace

Year parseYear(const QByteArray &json, int year)
{
    Year out;
    out.year = year;

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
    if (document.isNull() || !document.isObject()) {
        out.error = QStringLiteral("not a JSON object: %1").arg(parseError.errorString());
        return out;
    }
    const QJsonObject root = document.object();
    const QJsonValue daysValue = root.value(QStringLiteral("days"));
    if (!daysValue.isArray()) {
        out.error = QStringLiteral("no \"days\" array");
        return out;
    }

    const QJsonObject location = root.value(QStringLiteral("location")).toObject();
    out.timeZone = location.value(QStringLiteral("tz")).toString();
    out.country = location.value(QStringLiteral("country")).toString();

    const QJsonObject attribution = root.value(QStringLiteral("attribution")).toObject();
    if (!attribution.value(QStringLiteral("text")).toString().isEmpty())
        out.attributionText = attribution.value(QStringLiteral("text")).toString();
    if (!attribution.value(QStringLiteral("url")).toString().isEmpty())
        out.attributionUrl = attribution.value(QStringLiteral("url")).toString();

    const QJsonObject method = root.value(QStringLiteral("method")).toObject();
    out.method.id = method.value(QStringLiteral("id")).toString();
    out.method.name = method.value(QStringLiteral("name")).toString();
    out.method.asr = method.value(QStringLiteral("asr")).toString();
    out.method.highlat = method.value(QStringLiteral("highlat")).toString();
    readAngleOrMinutes(method.value(QStringLiteral("fajr")), &out.method.fajrAngle, &out.method.fajrMinutes);
    readAngleOrMinutes(method.value(QStringLiteral("isha")), &out.method.ishaAngle, &out.method.ishaMinutes);

    const QTimeZone zone(out.timeZone.toUtf8());
    const bool haveZone = !out.timeZone.isEmpty() && zone.isValid();
    const QStringList keys { QStringLiteral("fajr"), QStringLiteral("sunrise"), QStringLiteral("dhuhr"),
                             QStringLiteral("asr"), QStringLiteral("maghrib"), QStringLiteral("isha") };

    const QJsonArray days = daysValue.toArray();
    out.days.reserve(days.size());
    for (const QJsonValue &entry : days) {
        if (!entry.isObject())
            continue;
        const QJsonObject object = entry.toObject();
        Day day;
        day.date = QDate::fromString(object.value(QStringLiteral("date")).toString().trimmed(), Qt::ISODate);
        if (!day.date.isValid())
            continue;
        day.hijri = parseHijri(object.value(QStringLiteral("hijri")));
        const QJsonObject utc = object.value(QStringLiteral("utc")).toObject();
        for (int i = 0; i < kPrayerCount; ++i) {
            const QString &key = keys.at(i);
            PrayerTime &slot = day.prayers.at(i);
            slot.local = parseClock(object.value(key));
            slot.utc = parseUtc(utc.value(key));
            if (slot.utc.isValid()) {
                if (haveZone)
                    slot.dayOffset = static_cast<int>(day.date.daysTo(slot.utc.toTimeZone(zone).date()));
                // A time the device cannot place in UTC keeps its wall clock
                // with offset 0; nothing in a healthy payload hits this branch.
            }
        }
        out.days.append(day);
    }

    if (out.days.isEmpty()) {
        out.error = QStringLiteral("no usable days");
        return out;
    }
    out.ok = true;
    return out;
}

const Day *dayFor(const QVector<Day> &days, const QDate &date)
{
    for (const Day &day : days) {
        if (day.date == date)
            return &day;
    }
    return nullptr;
}

Day *dayFor(QVector<Day> &days, const QDate &date)
{
    for (Day &day : days) {
        if (day.date == date)
            return &day;
    }
    return nullptr;
}

} // namespace islamic
