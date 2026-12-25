#include "Cache.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>

#include <cmath>

namespace islamic {

namespace {

QString coordinate(double value)
{
    return QString::number(value, 'f', 2).replace(QLatin1Char('-'), QLatin1Char('m'));
}

} // namespace

Cache::Cache(const QString &root)
    : m_root(root.isEmpty() ? defaultRoot() : root)
{
}

QString Cache::defaultRoot()
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(base).filePath(QStringLiteral("islamic-times"));
}

QString Cache::yearKey(double latitude, double longitude, int year)
{
    return QStringLiteral("year_%1_lat%2_lon%3.json")
        .arg(year)
        .arg(coordinate(latitude), coordinate(longitude));
}

QString Cache::path(const QString &key) const
{
    return QDir(m_root).filePath(key);
}

QByteArray Cache::read(const QString &key) const
{
    QFile file(path(key));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return file.readAll();
}

bool Cache::write(const QString &key, const QByteArray &body) const
{
    if (body.isEmpty())
        return false;
    QDir().mkpath(m_root);
    QSaveFile file(path(key));
    if (!file.open(QIODevice::WriteOnly))
        return false;
    if (file.write(body) != body.size()) {
        file.cancelWriting();
        return false;
    }
    return file.commit();
}

qint64 Cache::ageSeconds(const QString &key) const
{
    const QFileInfo info(path(key));
    if (!info.exists())
        return -1;
    const QDateTime modified = info.lastModified();
    if (!modified.isValid())
        return 0;
    return qMax<qint64>(0, modified.secsTo(QDateTime::currentDateTimeUtc()));
}

} // namespace islamic
