#include <QApplication>
#include <QDebug>
#include <QFileInfo>
#include <QTimer>

#include "resora/resoraimport.h"

#include "mainwindow.h"
#include "singleinstance/foreground.h"
#include "singleinstance/instanceclient.h"
#include "singleinstance/instanceserver.h"
#include "ui/brand.h"
#include "ui/theme.h"

namespace {
// The first .resora given on the command line (Windows file association passes "%1"), or empty.
QString resoraArgument()
{
    for (const QString &arg : QCoreApplication::arguments().mid(1)) {
        const QFileInfo fi(arg);
        if (fi.suffix().compare(QStringLiteral("resora"), Qt::CaseInsensitive) == 0 && fi.isFile())
            return fi.absoluteFilePath();
    }
    return {};
}
}  // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // A .resora given to a second launch goes to the running instance, which opens it and comes to the front.
    // If no instance answers, this process continues exactly as a normal first launch.
    // A launch with no .resora only asks the running window to come forward.
    const QString requested = resoraArgument();
    const QString serverName = singleinstance::InstanceServer::defaultServerName();
    const auto result = requested.isEmpty()
        ? singleinstance::forwardActivateRequest(serverName)
        : singleinstance::forwardOpenRequest(serverName, requested);
    if (result == singleinstance::ForwardResult::Forwarded)
        return 0;

    Theme::applyPalette(app);
    app.setApplicationName(Brand::name());
    app.setApplicationDisplayName(Brand::name());
    app.setApplicationVersion(Brand::version());
    app.setWindowIcon(Brand::icon());
    // Remove extraction folders abandoned by a crashed session (conservative; see docs/RESORA_FORMAT.md).
    const resora::SweepReport swept = resora::sweepStaleCache();
    if (swept.removed > 0 || swept.failed > 0)
        qInfo() << "RESORA cache sweep: removed" << swept.removed << "stale folder(s), failed" << swept.failed;
    MainWindow window;
    window.show();

    // Later launches hand their .resora to this window. If the name is taken (e.g. a race with another
    // starting instance), this process simply runs without forwarding, as before.
    singleinstance::InstanceServer server;
    if (server.listen(singleinstance::InstanceServer::defaultServerName())) {
        auto bringForward = [&window] {
            if (window.isMinimized())
                window.showNormal();
            window.raise();
            window.activateWindow();
            singleinstance::bringToForeground(window.winId());
        };
        QObject::connect(&server, &singleinstance::InstanceServer::openRequested, &window, [&window, bringForward](const QString &path) {
            bringForward();
            window.openDashboardPath(path);
        });
        QObject::connect(&server, &singleinstance::InstanceServer::activateRequested, &window, bringForward);
    }

    if (!requested.isEmpty())
        QTimer::singleShot(0, &window, [&window, requested] { window.openDashboardPath(requested); });
    return app.exec();
}
