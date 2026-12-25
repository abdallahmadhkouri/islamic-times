// islamic-calc -- the local calculation from a terminal.
//
//   islamic-calc <lat> <lon> <from-date> <to-date> <method> [asr] [highlat] [tz]
//       Prints one TSV row per day: date, Hijri date, the six UTC clocks
//       (an impossible time is "-").
//
//   islamic-calc --fixture <year.json>
//       Recomputes every day of a provider payload and reports how many
//       values differ from it. Exit code 0 when nothing differs.
//
// The tool exists for the comparison runs recorded in COMPARE.md: the same
// numbers a test asserts, from the command line, against a payload or a
// sheet.

#include "Calc.h"
#include "Cache.h"
#include "Hijri.h"
#include "Methods.h"
#include "Service.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QTextStream>
#include <QTemporaryDir>
#include <QTimeZone>

#include <functional>
#include <limits>

using namespace islamic;

namespace {

QString ruleId(HighLatitudeRule rule)
{
    switch (rule) {
    case HighLatitudeRule::SeventhOfTheNight: return QStringLiteral("seventh_of_the_night");
    case HighLatitudeRule::TwilightAngle: return QStringLiteral("twilight_angle");
    case HighLatitudeRule::MiddleOfTheNight: break;
    }
    return QStringLiteral("middle_of_the_night");
}

HighLatitudeRule ruleFromId(const QString &id)
{
    if (id == QLatin1String("seventh_of_the_night"))
        return HighLatitudeRule::SeventhOfTheNight;
    if (id == QLatin1String("twilight_angle"))
        return HighLatitudeRule::TwilightAngle;
    return HighLatitudeRule::MiddleOfTheNight;
}

CalcParams paramsFromJson(const QJsonObject &method)
{
    CalcParams p;
    p.fajrAngle = method.value(QStringLiteral("fajr")).toDouble(18.0);
    p.ishaAngle = method.value(QStringLiteral("isha")).toDouble(0.0);
    p.ishaInterval = method.value(QStringLiteral("isha_interval")).toInt(0);
    p.ishaIntervalRamadan = method.value(QStringLiteral("isha_interval_ramadan")).toInt(0);
    p.maghribAngle = method.value(QStringLiteral("maghrib")).toDouble(0.0);
    p.asrFactor = method.value(QStringLiteral("asr")).toString() == QLatin1String("hanafi") ? 2.0 : 1.0;
    p.highlat = ruleFromId(method.value(QStringLiteral("highlat")).toString());
    p.moonsighting = method.value(QStringLiteral("id")).toString() == QLatin1String("moonsighting");
    const QJsonObject adj = method.value(QStringLiteral("adjustments")).toObject();
    static const char *keys[] = { "fajr", "sunrise", "dhuhr", "asr", "maghrib", "isha" };
    for (int i = 0; i < kPrayerCount; ++i)
        p.adjustments.at(i) = adj.value(QLatin1String(keys[i])).toInt(0);
    return p;
}

QString clockOf(const QDateTime &utc, const QTimeZone &zone)
{
    if (!utc.isValid())
        return QStringLiteral("-");
    return utc.toTimeZone(zone).toString(QStringLiteral("HH:mm"));
}

int runFixture(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QTextStream(stderr) << "cannot read " << path << "\n";
        return 2;
    }
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    const QJsonObject location = root.value(QStringLiteral("location")).toObject();
    const double lat = location.value(QStringLiteral("lat")).toDouble();
    const double lon = location.value(QStringLiteral("lon")).toDouble();
    const QTimeZone zone(location.value(QStringLiteral("tz")).toString().toUtf8());
    const CalcParams params = paramsFromJson(root.value(QStringLiteral("method")).toObject());

    static const char *keys[] = { "fajr", "sunrise", "dhuhr", "asr", "maghrib", "isha" };
    int total = 0;
    int equal = 0;
    int shown = 0;
    const QJsonArray days = root.value(QStringLiteral("days")).toArray();
    for (const QJsonValue &value : days) {
        const QJsonObject day = value.toObject();
        const QDate date = QDate::fromString(day.value(QStringLiteral("date")).toString(), Qt::ISODate);
        const QStringList hijri = day.value(QStringLiteral("hijri")).toString().split(QLatin1Char('-'));
        const int hijriMonth = hijri.size() == 3 ? hijri.at(1).toInt() : 0;
        const CalcTimes times = calculate(date, lat, lon, params, hijriMonth);
        for (int i = 0; i < kPrayerCount; ++i) {
            const QString expected = day.value(QLatin1String(keys[i])).isNull()
                ? QStringLiteral("-")
                : day.value(QLatin1String(keys[i])).toString();
            const QString got = clockOf(times.utc.at(i), zone);
            ++total;
            if (got == expected) {
                ++equal;
            } else if (shown < 20) {
                ++shown;
                QTextStream(stdout) << "  " << day.value(QStringLiteral("date")).toString() << " "
                                    << keys[i] << ": payload " << expected << ", ours " << got << "\n";
            }
        }
    }
    QTextStream(stdout) << path << ": " << equal << "/" << total << " values match\n";
    return equal == total ? 0 : 1;
}

// Every method of the provider's list at one place, as the matrix fixture
// holds them: sets[] { method, days[] { date, hijri, six clocks } }.
int runMatrix(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QTextStream(stderr) << "cannot read " << path << "\n";
        return 2;
    }
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    const QJsonObject place = root.value(QStringLiteral("place")).toObject();
    const double lat = place.value(QStringLiteral("lat")).toDouble();
    const double lon = place.value(QStringLiteral("lon")).toDouble();
    const QTimeZone zone(place.value(QStringLiteral("tz")).toString().toUtf8());
    const QString country = root.value(QStringLiteral("country")).toString();

    static const char *keys[] = { "fajr", "sunrise", "dhuhr", "asr", "maghrib", "isha" };
    int total = 0, equal = 0, shown = 0;
    int methodChecks = 0, methodDiffs = 0;
    QMap<QString, QPair<int, int>> perMethod;
    for (const QJsonValue &setValue : root.value(QStringLiteral("sets")).toArray()) {
        const QJsonObject set = setValue.toObject();
        const QJsonObject method = set.value(QStringLiteral("method")).toObject();
        const QString id = method.value(QStringLiteral("id")).toString();
        // The method as OUR table holds it (this is what the matrix checks),
        // with the country's Asr rule; the payload's own copy is only read
        // for the expected clocks.
        const CalcParams params = paramsForMethod(id, country);
        // The payload's method block must describe the same method.
        ++methodChecks;
        if (method.value(QStringLiteral("fajr")).toDouble() != params.fajrAngle
            || (method.value(QStringLiteral("asr")).toString() == QLatin1String("hanafi")) != (params.asrFactor > 1.5)
            || method.value(QStringLiteral("highlat")).toString() != ruleId(params.highlat)) {
            QTextStream(stdout) << "  method " << id << ": table and payload differ\n";
            ++methodDiffs;
        }
        for (const QJsonValue &dayValue : set.value(QStringLiteral("days")).toArray()) {
            const QJsonObject day = dayValue.toObject();
            const QDate date = QDate::fromString(day.value(QStringLiteral("date")).toString(), Qt::ISODate);
            const QStringList hijri = day.value(QStringLiteral("hijri")).toString().split(QLatin1Char('-'));
            const int hijriMonth = hijri.size() == 3 ? hijri.at(1).toInt() : 0;
            const CalcTimes times = calculate(date, lat, lon, params, hijriMonth);
            for (int i = 0; i < kPrayerCount; ++i) {
                const QJsonValue expectValue = day.value(QLatin1String(keys[i]));
                const QString expected = expectValue.isNull() ? QStringLiteral("-") : expectValue.toString();
                const QString got = clockOf(times.utc.at(i), zone);
                ++total;
                perMethod[id].second += 1;
                if (got == expected) {
                    ++equal;
                    perMethod[id].first += 1;
                } else if (shown < 30) {
                    ++shown;
                    QTextStream(stdout) << "  " << id << " " << day.value(QStringLiteral("date")).toString()
                                        << " " << keys[i] << ": provider " << expected << ", ours " << got << "\n";
                }
            }
        }
    }
    for (auto it = perMethod.cbegin(); it != perMethod.cend(); ++it) {
        if (it.value().first != it.value().second)
            QTextStream(stdout) << "  method " << it.key() << ": " << it.value().first << "/" << it.value().second << "\n";
    }
    QTextStream(stdout) << path << ": " << equal << "/" << total << " values match, "
                        << (methodChecks - methodDiffs) << "/" << methodChecks << " method tables agree\n";
    return (equal == total && methodDiffs == 0) ? 0 : 1;
}


// Timings on this machine, best of several runs: what the local source costs
// against what the provider's cached payloads cost to parse. Printed in
// milliseconds with three decimals.
int runBench(const QStringList &fixtures)
{
    const double lat = 34.85;
    const double lon = 9.14;
    const QTimeZone zone("Africa/Tunis");
    const CalcParams params = paramsForCountry(QStringLiteral("TN"));

    auto bestUs = [](int runs, const std::function<int()> &fn) {
        qint64 best = std::numeric_limits<qint64>::max();
        for (int i = 0; i < runs; ++i) {
            QElapsedTimer timer;
            timer.start();
            const int sink = fn();
            Q_UNUSED(sink);
            best = qMin(best, timer.nsecsElapsed());
        }
        return best / 1000.0;
    };

    const double calcMs = bestUs(20, [&] {
        int ok = 0;
        for (QDate d(2026, 1, 1); d.year() == 2026; d = d.addDays(1)) {
            const CalcTimes t = calculate(d, lat, lon, params, 0);
            ok += t.utc.at(0).isValid() ? 1 : 0;
        }
        return ok;
    }) / 1000.0;

    const double yearMs = bestUs(20, [&] {
        const Year y = yearFromCalculation(2026, lat, lon, zone, params, QStringLiteral("tn_ministry"));
        return int(y.days.size());
    }) / 1000.0;

    const double twoYearsMs = bestUs(20, [&] {
        const Year a = yearFromCalculation(2026, lat, lon, zone, params, QStringLiteral("tn_ministry"));
        const Year b = yearFromCalculation(2027, lat, lon, zone, params, QStringLiteral("tn_ministry"));
        return int(a.days.size() + b.days.size());
    }) / 1000.0;

    QTextStream out(stdout);
    out.setRealNumberNotation(QTextStream::FixedNotation);
    out.setRealNumberPrecision(3);
    out << "bench: calculate() 365 days .......... " << calcMs << " ms\n";
    out << "bench: yearFromCalculation 2026 ...... " << yearMs << " ms\n";
    out << "bench: two years (local Service) ..... " << twoYearsMs << " ms\n";

    const double serviceLocalMs = bestUs(10, [&] {
        Service service;
        service.setSource(QStringLiteral("local"));
        service.setCountry(QStringLiteral("TN"));
        service.setTimeZone(QStringLiteral("Africa/Tunis"));
        service.setLocation(lat, lon);
        return int(service.day().value(QStringLiteral("prayers")).toList().size());
    }) / 1000.0;
    out << "bench: Service local, setLocation -> day . " << serviceLocalMs << " ms\n";

    // The provider path from a warm cache: the same two payloads the Service
    // would read at startup (only when two fixtures are given).
    if (fixtures.size() >= 2) {
        QByteArray bodies[2];
        for (int i = 0; i < 2; ++i) {
            QFile file(fixtures.at(i));
            if (file.open(QIODevice::ReadOnly))
                bodies[i] = file.readAll();
        }
        if (!bodies[0].isEmpty() && !bodies[1].isEmpty()) {
            QTemporaryDir dir;
            {
                Cache cache(dir.path());
                cache.write(Cache::yearKey(lat, lon, 2026), bodies[0]);
                cache.write(Cache::yearKey(lat, lon, 2027), bodies[1]);
            }
            const double providerMs = bestUs(5, [&] {
                Service service;
                service.setCacheRoot(dir.path());
                service.setLocation(lat, lon);
                return int(service.day().value(QStringLiteral("prayers")).toList().size());
            }) / 1000.0;
            out << "bench: Service provider, cache -> day ..... " << providerMs << " ms\n";
        }
    }

    for (const QString &path : fixtures) {
        QByteArray body;
        QFile file(path);
        if (file.open(QIODevice::ReadOnly))
            body = file.readAll();
        if (body.isEmpty()) {
            out << "bench: cannot read " << path << "\n";
            continue;
        }
        const double parseMs = bestUs(10, [&] {
            const Year y = parseYear(body, 2026);
            return int(y.days.size());
        }) / 1000.0;
        out << "bench: parseYear " << path << " ... " << parseMs << " ms (" << body.size() << " bytes)\n";
    }
    return 0;
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const QStringList args = app.arguments();
    QTextStream out(stdout);

    if (args.size() == 3 && args.at(1) == QLatin1String("--fixture"))
        return runFixture(args.at(2));
    if (args.size() == 3 && args.at(1) == QLatin1String("--matrix"))
        return runMatrix(args.at(2));
    if (args.size() >= 2 && args.at(1) == QLatin1String("--bench"))
        return runBench(args.mid(2));

    if (args.size() < 6) {
        QTextStream(stderr) << "usage: islamic-calc <lat> <lon> <from> <to> <method> [asr] [highlat] [tz]\n"
                            << "       islamic-calc --fixture <year.json>\n"
                            << "       islamic-calc --matrix <methods.json>\n"
                            << "       islamic-calc --bench [payload.json ...]\n";
        return 2;
    }
    const double lat = args.at(1).toDouble();
    const double lon = args.at(2).toDouble();
    const QDate from = QDate::fromString(args.at(3), Qt::ISODate);
    const QDate to = QDate::fromString(args.at(4), Qt::ISODate);
    const QString methodId = args.at(5);
    if (!from.isValid() || !to.isValid() || !calcMethod(methodId)) {
        QTextStream(stderr) << "bad date or unknown method\n";
        return 2;
    }
    CalcParams params = paramsForMethod(methodId);
    if (args.size() > 6 && !args.at(6).isEmpty() && args.at(6) != QLatin1String("-"))
        params.asrFactor = args.at(6) == QLatin1String("hanafi") ? 2.0 : 1.0;
    if (args.size() > 7 && !args.at(7).isEmpty() && args.at(7) != QLatin1String("-"))
        params.highlat = ruleFromId(args.at(7));
    const QTimeZone zone = args.size() > 8 ? QTimeZone(args.at(8).toUtf8()) : QTimeZone::utc();

    for (QDate date = from; date <= to; date = date.addDays(1)) {
        const HijriDate hijri = hijriForDate(date);
        const CalcTimes times = calculate(date, lat, lon, params, hijri.month);
        out << date.toString(Qt::ISODate) << "\t"
            << hijri.year << "-" << hijri.month << "-" << hijri.day;
        for (int i = 0; i < kPrayerCount; ++i)
            out << "\t" << clockOf(times.utc.at(i), zone);
        out << "\n";
    }
    return 0;
}
