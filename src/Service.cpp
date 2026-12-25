#include "Service.h"

#include "Calc.h"
#include "Countdown.h"
#include "Downloader.h"
#include "Events.h"
#include "Methods.h"

#include <QDateTime>
#include <QMetaObject>
#include <QPointer>
#include <QRunnable>
#include <QThreadPool>
#include <QTimeZone>
#include <QTimer>
#include <QUrl>

#include <cmath>

namespace islamic {

namespace {

const char kTimesBase[] = "https://api.iqamah.net/v1/times/";

bool validCoordinates(double latitude, double longitude)
{
    if (!std::isfinite(latitude) || !std::isfinite(longitude))
        return false;
    if (latitude < -90.0 || latitude > 90.0 || longitude < -180.0 || longitude > 180.0)
        return false;
    // Null island: a city whose coordinates never arrived is not a place.
    if (std::abs(latitude) < 0.0001 && std::abs(longitude) < 0.0001)
        return false;
    return true;
}

} // namespace

Service::Service(QObject *parent)
    : QObject(parent)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(1000);
    m_timer->setTimerType(Qt::CoarseTimer);
    connect(m_timer, &QTimer::timeout, this, &Service::tick);
    m_timer->start();
}

Service::~Service()
{
    // Any worker still in flight holds a QPointer to us and skips its callback.
    ++m_generation;
}

void Service::setCacheRoot(const QString &root)
{
    m_cache.setRoot(root);
}

void Service::setLocation(double latitude, double longitude)
{
    if (!validCoordinates(latitude, longitude))
        return;
    const bool same = m_hasLocation
        && std::abs(latitude - m_latitude) < 1e-6
        && std::abs(longitude - m_longitude) < 1e-6;
    if (same)
        return;

    m_latitude = latitude;
    m_longitude = longitude;
    m_hasLocation = true;
    ++m_generation;             // anything in flight was for the old place
    if (m_source == Source::Local) {
        rebuildLocalYears();
        publish();
        return;
    }
    loadCachedYears();
    publish();
    maybeFetch(false);
}

void Service::setSource(const QString &source)
{
    const Source next = source.compare(QLatin1String("local"), Qt::CaseInsensitive) == 0
        ? Source::Local : Source::Provider;
    if (next == m_source)
        return;
    m_source = next;
    ++m_generation;
    m_years.clear();
    m_span.clear();
    m_publishedDate = QDate();
    if (!m_hasLocation)
        return;
    if (m_source == Source::Local) {
        rebuildLocalYears();
        publish();
    } else {
        loadCachedYears();
        publish();
        maybeFetch(false);
    }
}

QString Service::source() const
{
    return m_source == Source::Local ? QStringLiteral("local") : QStringLiteral("provider");
}

void Service::setCountry(const QString &country)
{
    const QString next = country.trimmed().toUpper();
    if (next == m_country)
        return;
    m_country = next;
    if (m_source == Source::Local && m_hasLocation) {
        rebuildLocalYears();
        publish();
    }
}

void Service::setTimeZone(const QString &ianaId)
{
    const QString next = ianaId.trimmed();
    if (next == m_timeZoneId)
        return;
    m_timeZoneId = next;
    if (m_source == Source::Local && m_hasLocation) {
        rebuildLocalYears();
        publish();
    }
}

QTimeZone Service::localZone() const
{
    if (!m_timeZoneId.isEmpty()) {
        const QTimeZone zone(m_timeZoneId.toUtf8());
        if (zone.isValid())
            return zone;
    }
    return QTimeZone::systemTimeZone();
}

void Service::rebuildLocalYears()
{
    m_years.clear();
    const QTimeZone zone = localZone();
    if (!zone.isValid()) {
        rebuildSpan();
        return;
    }
    const QString methodId = m_country.isEmpty() ? QStringLiteral("mwl") : defaultMethodId(m_country);
    const CalcParams params = m_country.isEmpty() ? paramsForMethod(methodId) : paramsForCountry(m_country);
    const MethodDef *def = calcMethod(methodId);
    const int thisYear = QDateTime::currentDateTimeUtc().toTimeZone(zone).date().year();
    for (int y : { thisYear, thisYear + 1 }) {
        Year year = yearFromCalculation(y, m_latitude, m_longitude, zone, params, methodId,
                                        def ? def->name : QString());
        if (year.ok)
            m_years.append(year);
    }
    rebuildSpan();
}

void Service::clearLocation()
{
    if (!m_hasLocation && m_map.isEmpty())
        return;
    m_hasLocation = false;
    ++m_generation;
    m_years.clear();
    m_span.clear();
    m_publishedDate = QDate();
    if (!m_map.isEmpty()) {
        m_map.clear();
        emit dayChanged(QVariant());
    }
}

void Service::refresh()
{
    if (m_source == Source::Local) {
        if (m_hasLocation) {
            rebuildLocalYears();
            publish();
        }
        return;
    }
    maybeFetch(true);
}

QString Service::locationTimeZone() const
{
    for (const Year &year : m_years) {
        if (year.ok && !year.timeZone.isEmpty())
            return year.timeZone;
    }
    return {};
}

QDate Service::currentDate() const
{
    const QString zoneId = locationTimeZone();
    if (!zoneId.isEmpty()) {
        const QTimeZone zone(zoneId.toUtf8());
        if (zone.isValid())
            return QDateTime::currentDateTimeUtc().toTimeZone(zone).date();
    }
    return QDate::currentDate();
}

const Year *Service::yearOf(int year) const
{
    for (const Year &entry : m_years) {
        if (entry.year == year)
            return &entry;
    }
    return nullptr;
}

void Service::rebuildSpan()
{
    QVector<Year> sorted = m_years;
    std::sort(sorted.begin(), sorted.end(),
              [](const Year &a, const Year &b) { return a.year < b.year; });
    m_span.clear();
    for (const Year &year : sorted) {
        if (!year.ok)
            continue;
        m_span += year.days;
    }
}

void Service::loadCachedYears()
{
    m_years.clear();
    const int thisYear = QDate::currentDate().year();
    for (int y : { thisYear, thisYear + 1 }) {
        const QByteArray body = m_cache.read(Cache::yearKey(m_latitude, m_longitude, y));
        if (body.isEmpty())
            continue;
        Year parsed = parseYear(body, y);
        if (parsed.ok)
            m_years.append(parsed);
    }
    rebuildSpan();
}

void Service::maybeFetch(bool force)
{
    if (!m_hasLocation || m_source == Source::Local)
        return;

    const int thisYear = currentDate().year();
    QVector<int> needed;
    for (int y : { thisYear, thisYear + 1 }) {
        const Year *entry = yearOf(y);
        const qint64 age = m_cache.ageSeconds(Cache::yearKey(m_latitude, m_longitude, y));
        const bool fresh = entry && entry->ok && age >= 0 && age < kRefreshSeconds;
        if (force || !fresh)
            needed.append(y);
    }
    if (needed.isEmpty())
        return;
    if (m_fetching) {
        m_pendingRefetch = true;
        return;
    }

    m_fetching = true;
    const quint64 generation = ++m_generation;
    const double latitude = m_latitude;
    const double longitude = m_longitude;
    const QString userAgent = m_userAgent;
    const Cache cache = m_cache;
    QPointer<Service> self(this);

    QThreadPool::globalInstance()->start(QRunnable::create(
        [self, generation, latitude, longitude, userAgent, cache, needed]() {
            QVector<Year> results;
            for (int y : needed) {
                const QUrl url(QStringLiteral("%1%2,%3/%4.json")
                                   .arg(QLatin1String(kTimesBase),
                                        QString::number(latitude, 'f', 2),
                                        QString::number(longitude, 'f', 2))
                                   .arg(y));
                const FetchResult fetched = httpGet(url, userAgent);
                Year year;
                year.year = y;
                if (fetched.ok) {
                    cache.write(Cache::yearKey(latitude, longitude, y), fetched.body);
                    year = parseYear(fetched.body, y);
                } else {
                    year.error = fetched.error;
                }
                results.append(year);
            }
            if (self) {
                QMetaObject::invokeMethod(
                    self.data(),
                    [self, generation, results]() {
                        if (self)
                            self->applyYears(generation, results);
                    },
                    Qt::QueuedConnection);
            }
        }));
}

void Service::applyYears(quint64 generation, const QVector<Year> &years)
{
    m_fetching = false;

    if (generation == m_generation) {
        QStringList errors;
        bool anyOk = false;
        for (const Year &result : years) {
            if (result.ok) {
                anyOk = true;
                bool replaced = false;
                for (Year &existing : m_years) {
                    if (existing.year == result.year) {
                        existing = result;
                        replaced = true;
                        break;
                    }
                }
                if (!replaced)
                    m_years.append(result);
            } else {
                errors << QStringLiteral("%1: %2").arg(result.year).arg(result.error);
                if (!yearOf(result.year))
                    m_years.append(result);
            }
        }
        rebuildSpan();
        publish();
        if (!anyOk && !errors.isEmpty())
            emit failed(errors.join(QStringLiteral("; ")));
    }

    if (m_pendingRefetch) {
        m_pendingRefetch = false;
        maybeFetch(false);
    }
}

void Service::tick()
{
    if (!m_hasLocation)
        return;
    const QDate today = currentDate();
    if (today != m_publishedDate || m_map.isEmpty()) {
        publish();
        if (m_map.isEmpty())
            maybeFetch(false);
    } else {
        publish();
    }
}

void Service::publish()
{
    if (!m_hasLocation) {
        if (!m_map.isEmpty()) {
            m_map.clear();
            emit dayChanged(QVariant());
        }
        return;
    }

    const QDateTime nowUtc = QDateTime::currentDateTimeUtc();
    const QDate today = currentDate();
    const Day *todayDay = dayFor(m_span, today);
    if (!todayDay || !todayDay->isValid()) {
        m_publishedDate = today;
        if (!m_map.isEmpty()) {
            m_map.clear();
            emit dayChanged(QVariant());
        }
        return;
    }

    const Day *tomorrow = dayFor(m_span, today.addDays(1));
    const Year *year = yearOf(today.year());

    MapInput in;
    in.today = *todayDay;
    in.tomorrow = tomorrow;
    in.events = aroundEvents(today, m_span);
    in.ramadan = ramadanInfo(today, m_span, nowUtc);
    in.jumuah = jumuahInfo(today, m_span, nowUtc);
    if (year && year->ok) {
        in.method = year->method.id;
        in.creditText = year->attributionText;
        in.creditUrl = year->attributionUrl;
    }

    const QVariantMap map = buildDayMap(in, nowUtc);
    m_publishedDate = today;
    if (map != m_map) {
        m_map = map;
        emit dayChanged(QVariant(m_map));
    }
}

} // namespace islamic
