// Real-volume low-disk test: calls the public export functions with NO seams, so the free space the
// code sees is the real free space of the target volume. Opt-in: set RESORA_REALVOL_DIR to a folder on
// a volume that is nearly full (the test skips when the variable is missing or the volume has room).
// Sources live in the system temp folder; only the export target lives on the constrained volume.

#include "resora/bundledexport.h"
#include "resora/linkedexport.h"

#include <QByteArray>
#include <QDir>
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

}  // namespace

class TstExportRealVolume : public QObject
{
    Q_OBJECT
    QString root_;                              // constrained volume folder (from env)
    QString mode_;                              // short | roomy | midwrite (env RESORA_REALVOL_MODE)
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

private slots:
    void initTestCase()
    {
        root_ = qEnvironmentVariable("RESORA_REALVOL_DIR");
        if (root_.isEmpty()) QSKIP("Set RESORA_REALVOL_DIR to a nearly full folder to run real-volume tests.");
        QVERIFY2(QDir(root_).exists(), qPrintable("RESORA_REALVOL_DIR does not exist: " + root_));
        mode_ = qEnvironmentVariable("RESORA_REALVOL_MODE", QStringLiteral("short"));
        if (mode_ != QLatin1String("short") && mode_ != QLatin1String("roomy") && mode_ != QLatin1String("midwrite"))
            QFAIL(qPrintable("RESORA_REALVOL_MODE must be short, roomy or midwrite: " + mode_));
        if (mode_ == QLatin1String("short") && volumeTooRoomy())
            QSKIP("Volume has at least 16 MiB free; not a low-disk volume.");
    }

    void requireMode(const char *wanted)
    {
        if (mode_ != QLatin1String(wanted)) QSKIP(qPrintable(QStringLiteral("Needs RESORA_REALVOL_MODE=%1").arg(wanted)));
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
        out_.reset();
        src_.reset();
    }

    // Real preflight: the volume is below the 16 MiB reserve, so Bundled must refuse before writing and
    // leave the previous destination and an empty folder behind.
    void bundledRefusedOnRealShortVolume()
    {
        requireMode("short");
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
        requireMode("short");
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
        requireMode("roomy");
        QVERIFY(writeFile(src("a.png"), 2 << 20));
        const QString dest = out("ok.resora");
        const auto r = exportBundled(bundledInput(src("a.png")), dest);
        QVERIFY2(r.ok(), qPrintable(QStringLiteral("export failed: %1").arg(int(r.error))));
        QVERIFY(QFileInfo(dest).size() > 0);
        QCOMPARE(entries(out_->path()), QStringList{"ok.resora"});
    }

    void linkedSucceedsOnRealVolume()
    {
        requireMode("roomy");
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

    // Mid-write (RESORA_REALVOL_MODE=midwrite): the volume has room for the preflight, so the export starts
    // writing. At the first partial write step the test fills the rest of the real volume, so the next write
    // hits the real out-of-space error. The export must report a space error after the writing stage began,
    // keep the previous destination and leave no temp file.
    void bundledMidWriteOutOfSpace()
    {
        requireMode("midwrite");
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
};

QTEST_APPLESS_MAIN(TstExportRealVolume)
#include "tst_exportrealvolume.moc"
