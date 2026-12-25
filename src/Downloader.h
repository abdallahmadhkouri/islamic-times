#pragma once

#include <QByteArray>
#include <QString>
#include <QUrl>

namespace islamic {

struct FetchResult {
    bool ok = false;
    QByteArray body;
    QString error;
};

// One blocking HTTPS GET with a redirect-following, timeout-bounded request.
// Runs on the caller's thread -- the service calls it from a worker.
FetchResult httpGet(const QUrl &url, const QString &userAgent, int timeoutMs = 30000);

} // namespace islamic
