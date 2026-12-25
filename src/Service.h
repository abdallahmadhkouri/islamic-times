#pragma once

#include "Cache.h"
#include "Map.h"
#include "Year.h"

#include <QObject>
#include <QTimeZone>
#include <QVariant>
#include <QVector>

class QTimer;

namespace islamic {

// The whole feature behind one QObject: remembers the place, reads the year
// payloads out of the cache at once, refreshes them from api.iqamah.net in a
// worker, and republishes the QVariantMap the tiles read once a second.
class Service : public QObject {
    Q_OBJECT
public:
    explicit Service(QObject *parent = nullptr);
    ~Service() override;

    Q_INVOKABLE void setLocation(double latitude, double longitude);
    Q_INVOKABLE void clearLocation();
    Q_INVOKABLE void refresh();          // re-fetch now, cache or not

    // Where the times come from. "provider" (the default) reads
    // api.iqamah.net's year files -- cache first, refresh in a worker.
    // "local" computes the two years in this process with the calculation
    // (Calc.h: yearFromCalculation, the country's method, the Umm al-Qura
    // Hijri): no network, no cache, no credit line. `country` (ISO 3166-1
    // alpha-2, e.g. "TN") picks the method and its Asr; `timeZone` (an IANA
    // id) the clock, the device's own when empty.
    Q_INVOKABLE void setSource(const QString &source);
    Q_INVOKABLE void setCountry(const QString &country);
    Q_INVOKABLE void setTimeZone(const QString &ianaId);
    QString source() const;

    QVariantMap day() const { return m_map; }
    QDate currentDate() const;            // "today" in the place's time zone when known
    bool hasLocation() const { return m_hasLocation; }

    void setUserAgent(const QString &userAgent) { m_userAgent = userAgent; }
    QString userAgent() const { return m_userAgent; }
    void setCacheRoot(const QString &root);
    Cache &cache() { return m_cache; }

    // The provider asks to cache: "A year file never changes; fetch it once".
    // A month between checks keeps a correction reachable without leaning on
    // the API on every launch.
    static constexpr qint64 kRefreshSeconds = 30 * 24 * 3600;
    static constexpr int kInPrayerMinutes = 20;

signals:
    void dayChanged(const QVariant &day);
    void failed(const QString &reason);

private:
    enum class Source { Provider, Local };

    void tick();
    void publish();
    void loadCachedYears();
    void maybeFetch(bool force);
    void applyYears(quint64 generation, const QVector<Year> &years);
    const Year *yearOf(int year) const;
    QString locationTimeZone() const;
    void rebuildSpan();
    void rebuildLocalYears();
    QTimeZone localZone() const;

    bool m_hasLocation = false;
    double m_latitude = 0.0;
    double m_longitude = 0.0;
    Source m_source = Source::Provider;
    QString m_country;
    QString m_timeZoneId;
    QString m_userAgent = QStringLiteral("islamic-times/2.0 (+https://github.com/abdallahmadhkouri/islamic-times)");
    Cache m_cache;
    QVector<Year> m_years;
    QVector<Day> m_span;          // every loaded year, date-sorted
    quint64 m_generation = 0;
    bool m_fetching = false;
    bool m_pendingRefetch = false;
    QTimer *m_timer = nullptr;
    QDate m_publishedDate;
    QVariantMap m_map;
};

} // namespace islamic
