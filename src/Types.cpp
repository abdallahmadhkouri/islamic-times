#include "Types.h"

namespace islamic {

QString prayerKeyId(PrayerKey key)
{
    switch (key) {
    case PrayerKey::Fajr: return QStringLiteral("fajr");
    case PrayerKey::Sunrise: return QStringLiteral("sunrise");
    case PrayerKey::Dhuhr: return QStringLiteral("dhuhr");
    case PrayerKey::Asr: return QStringLiteral("asr");
    case PrayerKey::Maghrib: return QStringLiteral("maghrib");
    case PrayerKey::Isha: return QStringLiteral("isha");
    }
    return {};
}

QVector<PrayerKey> prayerKeys()
{
    return { PrayerKey::Fajr, PrayerKey::Sunrise, PrayerKey::Dhuhr,
             PrayerKey::Asr, PrayerKey::Maghrib, PrayerKey::Isha };
}

bool isPrayer(PrayerKey key)
{
    return key != PrayerKey::Sunrise;
}

} // namespace islamic
