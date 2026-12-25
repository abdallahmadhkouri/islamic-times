#pragma once

#include "Cache.h"
#include "Map.h"
#include "Year.h"

#include <QObject>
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
    void tick();
    void publish();
    void loadCachedYears();
    void maybeFetch(bool force);
    void applyYears(quint64 generation, const QVector<Year> &years);
    const Year *yearOf(int year) const;
    QString locationTimeZone() const;
    void rebuildSpan();

    bool m_hasLocation = false;
    double m_latitude = 0.0;
    double m_longitude = 0.0;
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
