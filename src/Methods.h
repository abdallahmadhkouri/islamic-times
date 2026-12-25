#pragma once

#include "Calc.h"

#include <QString>
#include <QVector>

namespace islamic {

// One calculation method the provider publishes in its methods list: the
// angles, the fixed Isha interval if it keeps one, the minute adjustments and
// the rules of the authority or convention (Asr, high latitudes).
struct MethodDef {
    QString id;
    QString name;
    CalcParams params;
    QString asr;      // "standard" or "hanafi" when the method carries its own, else empty
};

const QVector<MethodDef> &calcMethods();
const MethodDef *calcMethod(const QString &id);     // nullptr when unknown

// The usual method of a country (ISO 3166-1 alpha-2, "TN" -> "tn_ministry");
// the fallback method (MWL) when the country is not in the table.
QString defaultMethodId(const QString &country, const QString &region = QString());

// Parameters for a method named explicitly: its angles, adjustments and high-
// latitude rule; its own Asr when it carries one, else the country's (or its
// region's, or the fallback "standard").
CalcParams paramsForMethod(const QString &methodId, const QString &country = QString(),
                           const QString &region = QString());

// Parameters for a place given its country (and an optional ISO 3166-2 region
// such as "TA" or "RU-TA"): the country's usual method with the country's
// overrides (Germany: MWL with Isha at 16.5) and its Asr. Unknown countries
// get the fallback (MWL, standard Asr).
CalcParams paramsForCountry(const QString &country, const QString &region = QString());

} // namespace islamic
