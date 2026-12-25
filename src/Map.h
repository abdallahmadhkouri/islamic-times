#pragma once

#include "Events.h"
#include "Types.h"

#include <QVariantMap>

namespace islamic {

// Everything a tile needs for one second of the day, assembled by a pure
// function so the shape can be tested without a network, a clock or a GUI.
struct MapInput {
    Day today;                   // invalid -> buildDayMap returns an empty map
    const Day *tomorrow = nullptr;
    EventsAround events;
    RamadanInfo ramadan;
    JumuahInfo jumuah;
    QString method;              // method id, e.g. "tn_ministry"
    QString creditText = QStringLiteral("Prayer times by Iqamah");
    QString creditUrl = QStringLiteral("https://iqamah.org");
};

QVariantMap buildDayMap(const MapInput &in, const QDateTime &nowUtc);

} // namespace islamic
