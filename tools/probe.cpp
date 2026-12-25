// Prints the day map the tiles read, as JSON, for a coordinate pair.
//   islamic-probe 34.85261 9.14391 [--cache <dir>] [--wait <seconds>]
#include "Service.h"

#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>
#include <QTextStream>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QStringList args = app.arguments();
    args.removeFirst();
    if (args.size() < 2) {
        QTextStream(stderr) << "usage: islamic-probe <lat> <lon> [--cache <dir>] [--wait <seconds>]\n";
        return 2;
    }
    const double lat = args.at(0).toDouble();
    const double lon = args.at(1).toDouble();
    QString cacheDir;
    int waitSeconds = 15;
    for (int i = 2; i + 1 < args.size(); ++i) {
        if (args.at(i) == QLatin1String("--cache"))
            cacheDir = args.at(i + 1);
        if (args.at(i) == QLatin1String("--wait"))
            waitSeconds = args.at(i + 1).toInt();
    }

    islamic::Service service;
    if (!cacheDir.isEmpty())
        service.setCacheRoot(cacheDir);
    service.setUserAgent(QStringLiteral("islamic-times-probe/2.0"));

    QTextStream out(stdout);
    QObject::connect(&service, &islamic::Service::dayChanged, &app, [&](const QVariant &day) {
        static int prints = 0;
        if (++prints > 1)
            return;   // the first map is the one to look at
        const QJsonObject object = QJsonObject::fromVariantMap(day.toMap());
        out << QJsonDocument(object).toJson(QJsonDocument::Indented);
        out.flush();
        QTimer::singleShot(50, &app, &QCoreApplication::quit);
    });
    QObject::connect(&service, &islamic::Service::failed, &app, [&](const QString &why) {
        QTextStream(stderr) << "failed: " << why << "\n";
        QTimer::singleShot(50, &app, &QCoreApplication::quit);
    });

    service.setLocation(lat, lon);
    if (service.day().isEmpty())
        QTimer::singleShot(waitSeconds * 1000, &app, &QCoreApplication::quit);
    return app.exec();
}
