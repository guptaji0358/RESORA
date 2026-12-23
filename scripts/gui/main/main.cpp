#include <QApplication>
#include <QDebug>
#include <QFileInfo>
#include <QTimer>

#include "resora/resoraimport.h"

#include "mainwindow.h"
#include "ui/brand.h"
#include "ui/theme.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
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
    // A .resora given on the command line (Windows file association passes "%1"): pre-fill the open dialog.
    for (const QString &arg : QCoreApplication::arguments().mid(1)) {
        const QFileInfo fi(arg);
        if (fi.suffix().compare(QStringLiteral("resora"), Qt::CaseInsensitive) == 0 && fi.isFile()) {
            const QString path = fi.absoluteFilePath();
            QTimer::singleShot(0, &window, [&window, path] { window.openDashboardPath(path); });
            break;
        }
    }
    return app.exec();
}
