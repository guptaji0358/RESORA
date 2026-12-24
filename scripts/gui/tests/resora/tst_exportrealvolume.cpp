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
        if (volumeTooRoomy()) QSKIP("Volume has at least 16 MiB free; not a low-disk volume.");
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
        QVERIFY(writeFile(src("a.png"), 1 << 20));
        const QString dest = out("keep-linked.resora");
        QVERIFY(writeFile(dest, 7));
        const auto r = exportLinked(linkedInput(src("a.png")), dest);
        QCOMPARE(r.error, ExportError::InsufficientStorage);
        QCOMPARE(entries(out_->path()), QStringList{"keep-linked.resora"});
        QCOMPARE(QFileInfo(dest).size(), qint64(7));
    }
};

QTEST_APPLESS_MAIN(TstExportRealVolume)
#include "tst_exportrealvolume.moc"
