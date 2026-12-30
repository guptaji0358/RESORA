// Real-volume low-disk test: calls the public export functions with NO seams, so the free space the
// code sees is the real free space of the target volume. Opt-in: set RESORA_REALVOL_DIR to a folder on
// a volume that is nearly full (the test skips when the variable is missing or the volume has room).
// Sources live in the system temp folder; only the export target lives on the constrained volume.
//
// RESORA_REALVOL_MODE=detach force-detaches a disposable VHD under the running export/open (simulated
// removal of removable media, NOT a real USB pull or power cut). Needs an elevated process and
// RESORA_REALVOL_VHD = the .vhd file whose volume holds RESORA_REALVOL_DIR. The VHD is only ever
// addressed by that file path, and nothing is detached unless its drive letter matches.

#include "resora/bundledexport.h"
#include "resora/linkedexport.h"
#include "resora/resoraimport.h"

#include <QByteArray>
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QProcess>
#include <QRegularExpression>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QStorageInfo>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

using namespace resora;

namespace {

constexpr qint64 kReserveBytes = 16LL << 20;  // export preflight reserve (see exportspace.h)

bool writeFile(const QString &path, qint64 bytes)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return false;
    QByteArray chunk(64 * 1024, '\x5a');
    for (qint64 done = 0; done < bytes;) {
        const qint64 n = qMin<qint64>(chunk.size(), bytes - done);
        if (f.write(chunk.constData(), n) != n) return false;
        done += n;
    }
    return true;
}

QStringList entries(const QString &dir)
{
    return QDir(dir).entryList(QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot, QDir::Name);
}

QByteArray sha(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    QCryptographicHash h(QCryptographicHash::Sha256);
    return h.addData(&f) ? h.result() : QByteArray();
}

// Every file and folder below `dir` with its size, for the log.
QString listing(const QString &dir)
{
    QStringList l;
    QDirIterator it(dir, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        l << QStringLiteral("%1 (%2)").arg(QDir(dir).relativeFilePath(it.filePath())).arg(it.fileInfo().size());
    }
    l.sort();
    return l.isEmpty() ? QStringLiteral("<empty>") : l.join(QStringLiteral(", "));
}

// Starts a PowerShell command that refers to the VHD only as $env:RESORA_REALVOL_VHD.
void startPs(QProcess &p, const QString &command)
{
    p.setProcessChannelMode(QProcess::MergedChannels);
    p.start(QStringLiteral("powershell.exe"),
            {"-NoProfile", "-NonInteractive", "-Command", "$ErrorActionPreference='Stop'; " + command});
}

bool finishPs(QProcess &p, QString *out = nullptr)
{
    // waitForFinished() returns false for a process that has already been reaped.
    const bool done = p.state() == QProcess::NotRunning || p.waitForFinished(120000);
    const QString text = QString::fromLocal8Bit(p.readAll()).trimmed();
    if (out) *out = text;
    const bool ok = done && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0;
    if (!ok) qWarning().noquote() << "powershell failed:" << text;
    return ok;
}

bool runPs(const QString &command, QString *out = nullptr)
{
    QProcess p;
    startPs(p, command);
    return finishPs(p, out);
}

const char *kDetach = "Dismount-DiskImage -ImagePath $env:RESORA_REALVOL_VHD | Out-Null";
const char *kLetter = "(Get-DiskImage -ImagePath $env:RESORA_REALVOL_VHD | Get-Disk | Get-Partition | Get-Volume).DriveLetter";

}  // namespace

class TstExportRealVolume : public QObject
{
    Q_OBJECT
    QString root_;                              // constrained volume folder (from env)
    QString mode_;                              // short | roomy | midwrite | sweep | detach (env RESORA_REALVOL_MODE)
    std::unique_ptr<QTemporaryDir> src_;        // sources on the system drive
    std::unique_ptr<QTemporaryDir> out_;        // targets on the constrained volume

    QString src(const QString &n) const { return src_->filePath(n); }
    QString out(const QString &n) const { return out_->filePath(n); }

    // Needs a large source; a fresh file of this size is far larger than the volume's free space.
    bool volumeTooRoomy() const
    {
        return QStorageInfo(root_).bytesAvailable() >= kReserveBytes;
    }

    BundledExportInput bundledInput(const QString &imgPath) const
    {
        BundledExportInput in;
        in.appVersion = QStringLiteral("test");
        in.layout = QJsonObject{{"active_view", "dashboard"}};
        in.charts = QJsonArray{QJsonObject{{"id", "c1"}, {"kind", "bar"}, {"series", QJsonArray()}}};
        in.analytics = QJsonObject{{"total", 1}};
        in.engineProtocol = 1;
        in.config = QJsonObject{{"recursive", true}};
        ExportImage e;
        e.sourcePath = imgPath;
        e.metadata = QJsonObject{{"format", "PNG"}, {"width", 1}, {"height", 1}, {"file_size", 0}, {"status", "ok"}};
        in.images = {e};
        return in;
    }

    LinkedExportInput linkedInput(const QString &imgPath) const
    {
        LinkedExportInput in;
        in.appVersion = QStringLiteral("test");
        in.layout = QJsonObject{{"active_view", "dashboard"}};
        in.charts = QJsonArray{QJsonObject{{"id", "c1"}, {"kind", "bar"}}};
        in.analytics = QJsonObject{{"total", 1}};
        in.engineProtocol = 1;
        in.config = QJsonObject{{"recursive", true}};
        LinkedImage e;
        e.sourcePath = imgPath;
        e.metadata = QJsonObject{{"format", "PNG"}, {"width", 640}, {"height", 480}, {"file_size", 1}, {"status", "ok"}};
        in.images = {e};
        return in;
    }

    // ---- detach mode (simulated removal) ----
    bool detached_ = false;

    bool rootIsOnVhd() const
    {
        QString letter;
        return runPs(QLatin1String(kLetter), &letter) && letter.size() == 1
               && root_.startsWith(letter + QLatin1Char(':'), Qt::CaseInsensitive);
    }

    void reattach()
    {
        QVERIFY(runPs(QStringLiteral("Mount-DiskImage -ImagePath $env:RESORA_REALVOL_VHD | Out-Null")));
        QElapsedTimer t;
        t.start();
        while (!QDir(root_).exists() && t.elapsed() < 30000) QTest::qWait(250);
        QVERIFY2(QDir(root_).exists(), "volume did not come back under the same letter");
        QVERIFY(rootIsOnVhd());
        detached_ = false;
        QString scan;  // read-only chkdsk (no /f); works for NTFS and exFAT
        runPs(QStringLiteral("$l = %1; chkdsk \"${l}:\"; exit 0").arg(QLatin1String(kLetter)), &scan);
        QStringList lines;
        for (const QString &line : scan.split('\n'))
            if (line.contains(QRegularExpression("problem|error|corrupt|orphan|found no|Windows has", QRegularExpression::CaseInsensitiveOption)))
                lines << line.trimmed();
        qInfo().noquote() << "reattached; chkdsk (read-only):" << (lines.isEmpty() ? scan.right(300) : lines.join(" | "));
    }

    // Commits everything written so far, so a later detach cannot lose the "previous file" from the cache.
    bool flushVolume() const
    {
        return rootIsOnVhd() && runPs(QStringLiteral("Write-VolumeCache -DriveLetter (%1)").arg(QLatin1String(kLetter)));
    }

    // Drives one detach from inside a progress callback. Call step() on every callback; once triggered the
    // PowerShell detach runs beside the operation, which is slowed to 300 ms per callback so that it is
    // still doing I/O when the volume goes away. `wait` = block until the volume is gone.
    struct Detacher
    {
        QProcess ps;
        bool started = false, finished = false, ok = false;
        int stageAtTrigger = -1, permilleAtTrigger = -1, permilleAtGone = -1;

        void step(bool trigger, bool wait, int stage, int permille)
        {
            if (!started) {
                if (!trigger) return;
                started = true;
                stageAtTrigger = stage;
                permilleAtTrigger = permille;
                startPs(ps, QLatin1String(kDetach));
            }
            if (finished) return;
            if (ps.waitForFinished(wait ? 120000 : 300)) {
                finished = true;
                ok = finishPs(ps);
                permilleAtGone = permille;
            }
        }
        // For operations that ended before the detach did.
        bool complete()
        {
            if (started && !finished) {
                finished = true;
                ok = finishPs(ps);
            }
            return started && ok;
        }
    };

    void addExportCases()
    {
        QTest::addColumn<bool>("linked");
        QTest::addColumn<int>("stage");
        QTest::addColumn<bool>("wait");
        const struct { const char *n; int stage; bool wait; } at[] = {
            {"writing-concurrent", ExportProgress::Writing, false},
            {"writing-blocked", ExportProgress::Writing, true},
            {"verifying", ExportProgress::Verifying, true},
            {"finalizing", ExportProgress::Finalizing, true},
        };
        for (const auto &a : at) {
            QTest::newRow(qPrintable(QStringLiteral("bundled-%1").arg(a.n))) << false << a.stage << a.wait;
            QTest::newRow(qPrintable(QStringLiteral("linked-%1").arg(a.n))) << true << a.stage << a.wait;
        }
    }

    // ~48 MiB container in both modes: Bundled from one large source, Linked from large thumbnails.
    BundledExportInput bigBundled() { return bundledInput(src("big.png")); }
    LinkedExportInput bigLinked()
    {
        LinkedExportInput in = linkedInput(src("a.png"));
        const LinkedImage one = in.images.first();
        in.images.clear();
        for (int i = 0; i < 48; ++i) {
            LinkedImage im = one;
            im.thumbnail = QByteArray(1 << 20, char('a' + i % 26));
            in.images << im;
        }
        return in;
    }

private slots:
    void initTestCase()
    {
        root_ = qEnvironmentVariable("RESORA_REALVOL_DIR");
        if (root_.isEmpty()) QSKIP("Set RESORA_REALVOL_DIR to a nearly full folder to run real-volume tests.");
        QVERIFY2(QDir(root_).exists(), qPrintable("RESORA_REALVOL_DIR does not exist: " + root_));
        mode_ = qEnvironmentVariable("RESORA_REALVOL_MODE", QStringLiteral("short"));
        if (mode_ != QLatin1String("short") && mode_ != QLatin1String("roomy") && mode_ != QLatin1String("midwrite")
            && mode_ != QLatin1String("sweep") && mode_ != QLatin1String("detach"))
            QFAIL(qPrintable("RESORA_REALVOL_MODE must be short, roomy, midwrite, sweep or detach: " + mode_));
        if (mode_ == QLatin1String("detach")) {
            const QString vhd = qEnvironmentVariable("RESORA_REALVOL_VHD");
            QVERIFY2(vhd.endsWith(".vhd", Qt::CaseInsensitive) && QFileInfo(vhd).isFile(), "RESORA_REALVOL_VHD must name the .vhd file");
            QVERIFY2(rootIsOnVhd(), "RESORA_REALVOL_DIR is not on the volume of RESORA_REALVOL_VHD; refusing to detach");
        }
        if (mode_ == QLatin1String("short") && volumeTooRoomy())
            QSKIP("Volume has at least 16 MiB free; not a low-disk volume.");
    }

    bool requireMode(const char *wanted) const
    {
        return mode_ == QLatin1String(wanted);
    }

    void init()
    {
        src_ = std::make_unique<QTemporaryDir>();
        QVERIFY(src_->isValid());
        out_ = std::make_unique<QTemporaryDir>(QDir(root_).filePath("resora-realvol-XXXXXX"));
        QVERIFY(out_->isValid());
    }

    void cleanup()
    {
        if (detached_ || (mode_ == QLatin1String("detach") && !QDir(root_).exists()))
            reattach();  // never leave a failed case detached
        out_.reset();
        src_.reset();
    }

    // Real preflight: the volume is below the 16 MiB reserve, so Bundled must refuse before writing and
    // leave the previous destination and an empty folder behind.
    void bundledRefusedOnRealShortVolume()
    {
        if (!requireMode("short")) QSKIP("Needs RESORA_REALVOL_MODE=short");
        QVERIFY(writeFile(src("a.png"), 1 << 20));
        const QString dest = out("keep.resora");
        QVERIFY(writeFile(dest, 7));
        const auto r = exportBundled(bundledInput(src("a.png")), dest);
        QCOMPARE(r.error, ExportError::InsufficientStorage);
        QCOMPARE(entries(out_->path()), QStringList{"keep.resora"});
        QCOMPARE(QFileInfo(dest).size(), qint64(7));
    }

    void linkedRefusedOnRealShortVolume()
    {
        if (!requireMode("short")) QSKIP("Needs RESORA_REALVOL_MODE=short");
        QVERIFY(writeFile(src("a.png"), 1 << 20));
        const QString dest = out("keep-linked.resora");
        QVERIFY(writeFile(dest, 7));
        const auto r = exportLinked(linkedInput(src("a.png")), dest);
        QCOMPARE(r.error, ExportError::InsufficientStorage);
        QCOMPARE(entries(out_->path()), QStringList{"keep-linked.resora"});
        QCOMPARE(QFileInfo(dest).size(), qint64(7));
    }

    // Roomy real volume (RESORA_REALVOL_MODE=roomy): a normal export must succeed and leave only the target.
    void bundledSucceedsOnRealVolume()
    {
        if (!requireMode("roomy")) QSKIP("Needs RESORA_REALVOL_MODE=roomy");
        QVERIFY(writeFile(src("a.png"), 2 << 20));
        const QString dest = out("ok.resora");
        const auto r = exportBundled(bundledInput(src("a.png")), dest);
        QVERIFY2(r.ok(), qPrintable(QStringLiteral("export failed: %1").arg(int(r.error))));
        QVERIFY(QFileInfo(dest).size() > 0);
        QCOMPARE(entries(out_->path()), QStringList{"ok.resora"});
    }

    void linkedSucceedsOnRealVolume()
    {
        if (!requireMode("roomy")) QSKIP("Needs RESORA_REALVOL_MODE=roomy");
        QVERIFY(writeFile(src("a.png"), 2 << 20));
        const QString dest = out("ok-linked.resora");
        const auto r = exportLinked(linkedInput(src("a.png")), dest);
        QVERIFY2(r.ok(), qPrintable(QStringLiteral("export failed: %1").arg(int(r.error))));
        QVERIFY(QFileInfo(dest).size() > 0);
        QCOMPARE(entries(out_->path()), QStringList{"ok-linked.resora"});
    }

    // Fills every free byte of the volume with a file in the volume root (outside the export folder).
    // Returns the number of bytes it could write before the volume refused.
    static qint64 fillVolume(const QString &path)
    {
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly)) return -1;
        QByteArray block(1 << 20, '\x5a');
        qint64 total = 0;
        for (;;) {
            const qint64 n = f.write(block);
            if (n != block.size()) break;
            total += n;
        }
        f.close();
        return total;
    }

    // Re-export over an existing target (RESORA_REALVOL_MODE=sweep). Both targets are written first while the
    // volume has room. Then the free space is set to several levels with a ballast file and both exporters
    // re-export over their targets. Below the 16 MiB reserve a success would be an anomaly (the unexplained
    // Linked re-export success from 2026-12-23/24); every level is recorded.
    void reExportSpaceSweep()
    {
        if (!requireMode("sweep")) QSKIP("Needs RESORA_REALVOL_MODE=sweep");
        QVERIFY(writeFile(src("a.png"), 1 << 20));
        const QString lk = out("sweep-linked.resora");
        const QString bd = out("sweep-bundled.resora");
        QCOMPARE(exportLinked(linkedInput(src("a.png")), lk).error, ExportError::None);
        QCOMPARE(exportBundled(bundledInput(src("a.png")), bd).error, ExportError::None);
        const QString ballast = QDir(root_).filePath("sweep-ballast.bin");
        const qint64 levels[] = {0, 1LL << 20, 4LL << 20, 8LL << 20, 12LL << 20, 15LL << 20, 16LL << 20, 17LL << 20, 24LL << 20};
        QStringList anomalies;
        for (qint64 want : levels) {
            QFile::remove(ballast);
            const qint64 cur = QStorageInfo(root_).bytesAvailable();
            if (want == 0) {
                fillVolume(ballast);  // use every byte
            } else if (cur > want) {
                QVERIFY(writeFile(ballast, cur - want));
            }
            const qint64 freeBefore = QStorageInfo(root_).bytesAvailable();
            const auto l = exportLinked(linkedInput(src("a.png")), lk);
            const auto b = exportBundled(bundledInput(src("a.png")), bd);
            qInfo().noquote() << QStringLiteral("sweep free=%1 KiB linked=%2 bundled=%3")
                                     .arg(freeBefore >> 10).arg(int(l.error)).arg(int(b.error));
            if (freeBefore < kReserveBytes) {
                if (l.ok()) anomalies << QStringLiteral("linked success below reserve at %1 KiB free").arg(freeBefore >> 10);
                if (b.ok()) anomalies << QStringLiteral("bundled success below reserve at %1 KiB free").arg(freeBefore >> 10);
            }
            QFile::remove(ballast);
        }
        QVERIFY2(anomalies.isEmpty(), qPrintable(anomalies.join("; ")));
        const QStringList expected{"sweep-bundled.resora", "sweep-linked.resora"};
        QCOMPARE(entries(out_->path()), expected);
    }

    // Mid-write (RESORA_REALVOL_MODE=midwrite): the volume has room for the preflight, so the export starts
    // writing. At the first partial write step the test fills the rest of the real volume, so the next write
    // hits the real out-of-space error. The export must report a space error after the writing stage began,
    // keep the previous destination and leave no temp file.
    void bundledMidWriteOutOfSpace()
    {
        if (!requireMode("midwrite")) QSKIP("Needs RESORA_REALVOL_MODE=midwrite");
        QVERIFY(writeFile(src("big.png"), 24LL << 20));
        const QString dest = out("keep.resora");
        QVERIFY(writeFile(dest, 7));
        const QString fillPath = QDir(root_).filePath("realvol-fill.bin");
        QFile::remove(fillPath);
        bool filled = false;
        qint64 filledBytes = 0;
        int maxPermille = 0;
        bool sawWriting = false;
        const auto r = exportBundled(bundledInput(src("big.png")), dest, [&](const ExportProgress &p) {
            maxPermille = qMax(maxPermille, p.permille);
            if (p.stage != ExportProgress::Writing) return true;
            sawWriting = true;
            if (!filled && p.done > 0 && p.done < p.total) {
                filled = true;
                filledBytes = fillVolume(fillPath);
            }
            return true;
        });
        QFile::remove(fillPath);
        qInfo() << "midwrite: error" << int(r.error) << "sawWriting" << sawWriting << "filledMiB"
                << (filledBytes / (1 << 20)) << "maxPermille" << maxPermille;
        QVERIFY2(filled, "the export never reached a partial write step");
        QVERIFY(filledBytes >= 0);
        QCOMPARE(r.error, ExportError::InsufficientStorage);
        QVERIFY(maxPermille < 1000);
        QCOMPARE(entries(out_->path()), QStringList{"keep.resora"});
        QCOMPARE(QFileInfo(dest).size(), qint64(7));
    }

    // Detach the VHD while an export writes over an existing export. After reattaching, either the export
    // reported success and the new file is complete, or it reported an error and the previous file is intact.
    void exportSurvivesDetach_data() { addExportCases(); }
    void exportSurvivesDetach()
    {
        if (!requireMode("detach")) QSKIP("Needs RESORA_REALVOL_MODE=detach");
        QFETCH(bool, linked);
        QFETCH(int, stage);
        QFETCH(bool, wait);
        QVERIFY(writeFile(src("a.png"), 1 << 20));
        QVERIFY(writeFile(src("big.png"), 48LL << 20));
        const QString dest = out("keep.resora");
        const ExportError first = linked ? exportLinked(linkedInput(src("a.png")), dest).error
                                         : exportBundled(bundledInput(src("a.png")), dest).error;
        QCOMPARE(first, ExportError::None);
        const QByteArray previous = sha(dest);
        QVERIFY(flushVolume());

        Detacher d;
        int lastStage = -1, lastPermille = -1;
        const auto progress = [&](const ExportProgress &p) {
            lastStage = p.stage;
            lastPermille = p.permille;
            const bool trigger = p.stage == stage && (stage != ExportProgress::Writing || p.done > p.total / 4);
            d.step(trigger, wait, p.stage, p.permille);
            return true;
        };
        QElapsedTimer t;
        t.start();
        const ExportResult r = linked ? ExportResult(exportLinked(bigLinked(), dest, progress))
                                      : exportBundled(bigBundled(), dest, progress);
        const qint64 ms = t.elapsed();
        const bool goneDuring = d.finished || !r.ok();
        QVERIFY2(d.complete(), "the detach was not triggered or failed; case proves nothing");
        detached_ = true;
        const bool visibleWhileGone = QFileInfo::exists(dest);
        qInfo().noquote() << QStringLiteral("RESULT error=%1 ms=%2 triggerStage=%3 triggerPermille=%4 goneDuringExport=%5 gonePermille=%6 destVisibleWhileDetached=%7 message=%8")
                                 .arg(int(r.error)).arg(ms).arg(d.stageAtTrigger).arg(d.permilleAtTrigger)
                                 .arg(goneDuring).arg(d.permilleAtGone).arg(visibleWhileGone).arg(r.message);
        qInfo() << "last progress: stage" << lastStage << "permille" << lastPermille;
        QVERIFY(!visibleWhileGone);
        reattach();
        const QByteArray now = sha(dest);
        const OpenResult o = openResora(dest, {QDir(src_->path()).filePath("cache")});
        qInfo().noquote() << "AFTER dest" << (now.isEmpty() ? "missing" : now == previous ? "previous-intact" : "changed")
                          << "open" << int(o.error) << o.message << "| folder:" << listing(out_->path())
                          << "| volume:" << listing(root_);
        QVERIFY2(goneDuring, "the export finished before the volume was gone; case proves nothing");
        if (r.ok()) {
            QVERIFY2(now != previous && o.ok(), "success was reported but the new export is not on the volume");
        } else {
            QVERIFY(!r.message.isEmpty());
            QCOMPARE(now, previous);
            QVERIFY2(o.ok(), qPrintable(o.message));
        }
    }

    // Detach the VHD while a document is opened from it (or, Linked, while its images are on it).
    void openSurvivesDetach_data()
    {
        QTest::addColumn<bool>("linked");
        QTest::addColumn<int>("stage");
        QTest::addColumn<bool>("wait");
        QTest::newRow("bundled-reading-blocked") << false << int(ImportProgress::Reading) << true;
        QTest::newRow("bundled-extracting-concurrent") << false << int(ImportProgress::Extracting) << false;
        QTest::newRow("bundled-extracting-blocked") << false << int(ImportProgress::Extracting) << true;
        QTest::newRow("linked-validating-blocked") << true << int(ImportProgress::Validating) << true;
    }
    void openSurvivesDetach()
    {
        if (!requireMode("detach")) QSKIP("Needs RESORA_REALVOL_MODE=detach");
        QFETCH(bool, linked);
        QFETCH(int, stage);
        QFETCH(bool, wait);
        const QString doc = linked ? src("doc.resora") : out("doc.resora");
        if (linked) {
            QVERIFY(writeFile(out("big.png"), 48LL << 20));
            QCOMPARE(exportLinked(linkedInput(out("big.png")), doc).error, ExportError::None);
        } else {
            QVERIFY(writeFile(src("big.png"), 48LL << 20));
            QCOMPARE(exportBundled(bundledInput(src("big.png")), doc).error, ExportError::None);
        }
        const QByteArray before = sha(doc);
        QVERIFY(flushVolume());
        // Drop the file cache of the volume so the open really reads from the device.
        const QString img = out("big.png");
        const QByteArray imgBefore = linked ? sha(img) : QByteArray();
        QVERIFY(runPs(QLatin1String(kDetach)));
        detached_ = true;
        reattach();

        const QString cache = QDir(src_->path()).filePath("cache");
        Detacher d;
        QElapsedTimer t;
        t.start();
        const OpenResult r = openResora(doc, {cache}, [&](const ImportProgress &p) {
            d.step(p.stage == stage, wait, p.stage, p.permille);
            return true;
        });
        const qint64 ms = t.elapsed();
        const bool goneDuring = d.finished || !r.ok();
        QVERIFY2(d.complete(), "the detach was not triggered or failed; case proves nothing");
        detached_ = true;
        QString link;
        if (!r.problems.isEmpty())
            link = QStringLiteral("linkState=%1 %2").arg(int(r.problems.first().state)).arg(r.problems.first().message);
        qInfo().noquote() << QStringLiteral("RESULT error=%1 containerError=%2 ms=%3 triggerPermille=%4 goneDuringOpen=%5 gonePermille=%6 message=%7 %8")
                                 .arg(int(r.error)).arg(int(r.containerError)).arg(ms).arg(d.permilleAtTrigger)
                                 .arg(goneDuring).arg(d.permilleAtGone).arg(r.message, link);
        qInfo().noquote() << "cache after open:" << listing(cache);
        reattach();
        QVERIFY2(goneDuring, "the open finished before the volume was gone; case proves nothing");
        QCOMPARE(sha(doc), before);
        if (linked) QCOMPARE(sha(img), imgBefore);
        if (!r.ok()) {
            QVERIFY(!r.message.isEmpty());
            QVERIFY2(QDir(cache).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).isEmpty(), "failed open left a cache folder");
        }
        const OpenResult again = openResora(doc, {QDir(src_->path()).filePath("cache2")});
        QVERIFY2(again.ok(), qPrintable(again.message));
    }
};

QTEST_GUILESS_MAIN(TstExportRealVolume)
#include "tst_exportrealvolume.moc"
