#include "Downloader.h"

#include <QEventLoop>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>

namespace islamic {

FetchResult httpGet(const QUrl &url, const QString &userAgent, int timeoutMs)
{
    FetchResult result;
    if (!url.isValid()) {
        result.error = QStringLiteral("invalid url");
        return result;
    }

    QNetworkAccessManager manager;
    manager.setRedirectPolicy(QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      userAgent.isEmpty() ? QStringLiteral("islamic-times/2.0") : userAgent);
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(timeoutMs);

    QNetworkReply *reply = manager.get(request);
    QEventLoop loop;
    QTimer guard;
    guard.setSingleShot(true);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&guard, &QTimer::timeout, &loop, [reply, &result]() {
        result.error = QStringLiteral("timeout");
        reply->abort();
    });
    guard.start(timeoutMs + 2000);
    loop.exec();
    guard.stop();

    if (result.error.isEmpty()) {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() != QNetworkReply::NoError) {
            result.error = QStringLiteral("HTTP %1: %2").arg(status).arg(reply->errorString());
        } else if (status < 200 || status >= 300) {
            result.error = QStringLiteral("HTTP %1").arg(status);
        } else {
            result.body = reply->readAll();
            result.ok = !result.body.isEmpty();
            if (!result.ok)
                result.error = QStringLiteral("empty body");
        }
    }
    reply->deleteLater();
    return result;
}

} // namespace islamic
