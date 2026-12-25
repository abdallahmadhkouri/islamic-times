#include "Map.h"

#include "Countdown.h"

namespace islamic {

namespace {

QString text(const QTime &time)
{
    return time.isValid() ? time.toString(QStringLiteral("HH:mm")) : QString();
}

QString stateId(NextState state)
{
    switch (state) {
    case NextState::WaitingAdhan: return QStringLiteral("waitingAdhan");
    case NextState::InPrayer: return QStringLiteral("inPrayer");
    case NextState::Idle: break;
    }
    return QStringLiteral("idle");
}

} // namespace

QVariantMap buildDayMap(const MapInput &in, const QDateTime &nowUtc)
{
    QVariantMap map;
    if (!in.today.isValid())
        return map;

    map.insert(QStringLiteral("date"), in.today.date.toString(Qt::ISODate));

    QVariantMap hijri;
    hijri.insert(QStringLiteral("year"), in.today.hijri.year);
    hijri.insert(QStringLiteral("month"), in.today.hijri.month);
    hijri.insert(QStringLiteral("day"), in.today.hijri.day);
    map.insert(QStringLiteral("hijri"), hijri);

    map.insert(QStringLiteral("method"), in.method);

    QVariantMap credit;
    credit.insert(QStringLiteral("text"), in.creditText);
    credit.insert(QStringLiteral("url"), in.creditUrl);
    map.insert(QStringLiteral("credit"), credit);

    QVariantList prayers;
    for (PrayerKey key : prayerKeys()) {
        QVariantMap row;
        row.insert(QStringLiteral("key"), prayerKeyId(key));
        row.insert(QStringLiteral("time"), text(in.today.prayer(key).local));
        row.insert(QStringLiteral("state"), rowState(in.today, key, nowUtc));
        prayers.append(row);
    }
    map.insert(QStringLiteral("prayers"), prayers);

    const NextPrayer next = nextPrayer(in.today, in.tomorrow, nowUtc);
    QString atLocal;
    if (next.state != NextState::Idle) {
        if (next.target.isValid() && in.today.prayer(next.key).utc == next.target)
            atLocal = text(in.today.prayer(next.key).local);
        else if (in.tomorrow && next.target.isValid()
                 && in.tomorrow->prayer(next.key).utc == next.target)
            atLocal = text(in.tomorrow->prayer(next.key).local);
    }
    QVariantMap nextMap;
    nextMap.insert(QStringLiteral("key"), prayerKeyId(next.key));
    nextMap.insert(QStringLiteral("at"), atLocal);
    nextMap.insert(QStringLiteral("seconds"), next.seconds);
    nextMap.insert(QStringLiteral("state"), stateId(next.state));
    nextMap.insert(QStringLiteral("jumua"), next.jumua);
    map.insert(QStringLiteral("next"), nextMap);

    QVariantMap event;
    event.insert(QStringLiteral("current"), in.events.currentId);
    event.insert(QStringLiteral("currentDaysAgo"), in.events.currentDaysAgo);
    event.insert(QStringLiteral("next"), in.events.nextId);
    event.insert(QStringLiteral("nextDays"), in.events.nextDaysAway);
    event.insert(QStringLiteral("nextDate"), in.events.nextDate.toString(Qt::ISODate));
    map.insert(QStringLiteral("event"), event);

    QVariantMap ramadan;
    ramadan.insert(QStringLiteral("active"), in.ramadan.active);
    if (in.ramadan.active) {
        ramadan.insert(QStringLiteral("day"), in.ramadan.day);
        ramadan.insert(QStringLiteral("imsak"), text(in.ramadan.imsak));
        ramadan.insert(QStringLiteral("iftar"), text(in.ramadan.iftar));
        ramadan.insert(QStringLiteral("toIftar"), in.ramadan.toIftar);
        ramadan.insert(QStringLiteral("toImsak"), in.ramadan.toImsak);
        ramadan.insert(QStringLiteral("progress"), in.ramadan.progress);
    } else {
        ramadan.insert(QStringLiteral("daysToStart"), in.ramadan.daysToStart);
        ramadan.insert(QStringLiteral("startDate"), in.ramadan.startDate.toString(Qt::ISODate));
    }
    map.insert(QStringLiteral("ramadan"), ramadan);

    QVariantMap jumuah;
    jumuah.insert(QStringLiteral("isToday"), in.jumuah.isToday);
    jumuah.insert(QStringLiteral("daysAway"), in.jumuah.daysAway);
    jumuah.insert(QStringLiteral("time"), text(in.jumuah.time));
    jumuah.insert(QStringLiteral("seconds"), in.jumuah.seconds);
    map.insert(QStringLiteral("jumuah"), jumuah);

    return map;
}

} // namespace islamic
