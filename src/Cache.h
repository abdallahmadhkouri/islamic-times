#pragma once

#include <QByteArray>
#include <QString>

namespace islamic {

// One file per (place, year) payload. The provider asks callers to cache:
// "A year file never changes; fetch it once, not on every page view or app
// launch" -- so the cache is the primary store and the network is a refresh.
class Cache {
public:
    explicit Cache(const QString &root = QString());

    QString root() const { return m_root; }
    void setRoot(const QString &root) { m_root = root; }

    // "year_2027_lat34.85_lon9.14.json" -- two decimals on both coordinates,
    // the '-' of a western longitude turned into 'm' so it stays a plain name.
    static QString yearKey(double latitude, double longitude, int year);

    QString path(const QString &key) const;
    QByteArray read(const QString &key) const;
    bool write(const QString &key, const QByteArray &body) const;
    qint64 ageSeconds(const QString &key) const;   // -1 when the file is absent

    static QString defaultRoot();

private:
    QString m_root;
};

} // namespace islamic
