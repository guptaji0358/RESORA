// Linked Data Export tests (Phase 3). Temporary data only; links resora_format + QtTest (no widgets).
#include "resora/linkedexport.h"
#include "resora/bundledexport.h"
#include "resora/destinationfinalizer.h"
#include "resora/exportcommon.h"
#include "resora/exportinternal.h"
#include "resora/exportseams.h"
#include "resora/resorareader.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QtTest>

using namespace resora;

namespace {
QByteArray pattern(qint64 n, int seed)
{
    QByteArray b(int(n), '\0');
    for (int i = 0; i < b.size(); ++i)
        b[i] = char((i * 31 + seed) & 0xFF);
    return b;
}
bool put(const QString &p, const QByteArray &d)
{
    QDir().mkpath(QFileInfo(p).absolutePath());
    QFile f(p);
    return f.open(QIODevice::WriteOnly) && f.write(d) == d.size();
}
QByteArray hexOf(const QByteArray &d) { return QCryptographicHash::hash(d, QCryptographicHash::Sha256).toHex(); }
QJsonObject jsonRes(Reader &r, const QString &id)
{
    QByteArray b;
    return r.readResource(id, &b).ok() ? QJsonDocument::fromJson(b).object() : QJsonObject();
}
// The same local file spelled through the loopback administrative share; empty when not reachable.
QString uncOf(const QString &local)
{
#ifdef Q_OS_WIN
    const QString abs = QFileInfo(local).absoluteFilePath();
    const QString unc = QStringLiteral("//localhost/%1$%2").arg(abs.at(0)).arg(abs.mid(2));
    return QFileInfo::exists(unc) ? unc : QString();
#else
    Q_UNUSED(local);
    return QString();
#endif
}
QStringList tmpLeftovers(const QString &dir) { return QDir(dir).entryList({QStringLiteral("*.tmp")}, QDir::Files); }
}  // namespace

class TstLinkedExport : public QObject
{
    Q_OBJECT
    QTemporaryDir dir_;
    QString p(const QString &n) const { return dir_.filePath(n); }
    LinkedExportInput base() const
    {
        LinkedExportInput in;
        in.appVersion = QStringLiteral("test");
        in.layout = QJsonObject{{"active_view", "dashboard"}};
        in.charts = QJsonArray{QJsonObject{{"id", "c1"}, {"kind", "bar"}}};
        in.analytics = QJsonObject{{"total", 2}};
        in.engineProtocol = 1;
        in.config = QJsonObject{{"recursive", true}};
        return in;
    }
    LinkedImage img(const QString &path, const QByteArray &thumb = {}) const
    {
        LinkedImage e;
        e.sourcePath = path;
        e.thumbnail = thumb;
        e.metadata = QJsonObject{{"format", "PNG"}, {"width", 640}, {"height", 480}, {"file_size", 1}, {"status", "ok"}};
        return e;
    }

private slots:
    void initTestCase() { QVERIFY(dir_.isValid()); }

    void referencesThumbnailsAndNoImageBytes()  // 1-4, 13, 14
    {
        const QByteArray a = pattern(5000, 1), b = pattern(7000, 2);
        QVERIFY(put(p("imgs/a.png"), a));
        QVERIFY(put(p("imgs/b.png"), b));
        auto in = base();
        in.images = {img(p("imgs/a.png"), "T1"), img(p("imgs/b.png"), "T2")};
        const auto r = exportLinked(in, p("out1.resora"));
        QVERIFY2(r.ok(), qPrintable(r.message));
        QCOMPARE(r.imageBytes, quint64(12000));
        Reader rd;
        QVERIFY(rd.open(p("out1.resora")).ok());  // integrity (header/dir/file/resource hashes)
        QCOMPARE(rd.resources().size(), 8);
        for (const auto &e : rd.resources())
            QVERIFY(e.type != TypeImage);
        QVERIFY(!rd.contains("image-0001"));
        QByteArray whole;
        { QFile f(p("out1.resora")); QVERIFY(f.open(QIODevice::ReadOnly)); whole = f.readAll(); }
        QVERIFY(!whole.contains(a.left(256)));  // original bytes absent
        QVERIFY(!whole.contains(b.left(256)));
        QVERIFY(whole.size() < 12000);
        QCOMPARE(jsonRes(rd, "manifest").value("mode").toString(), QString("linked"));
        QCOMPARE(jsonRes(rd, "analytics").value("data").toObject().value("total").toInt(), 2);
        QByteArray t;
        QVERIFY(rd.readResource("thumb-0002", &t).ok());
        QCOMPARE(t, QByteArray("T2"));
        const auto recs = jsonRes(rd, "images-index").value("images").toArray();
        QCOMPARE(recs.size(), 2);
        const auto l = recs[0].toObject().value("linked").toObject();
        QCOMPARE(l.value("path").toString(), QDir::cleanPath(QFileInfo(p("imgs/a.png")).absoluteFilePath()));
        QCOMPARE(l.value("sha256").toString().toLatin1(), hexOf(a));
        QCOMPARE(l.value("size").toInt(), 5000);
        QCOMPARE(l.value("width").toInt(), 640);
        QCOMPARE(l.value("file_name").toString(), QString("a.png"));
        QVERIFY(l.value("relative_path").isNull());
        QVERIFY(recs[0].toObject().value("bundled").isUndefined());
        QCOMPARE(tmpLeftovers(dir_.path()), QStringList());
    }

    void commonResourcesMatchBundled()
    {
        QVERIFY(put(p("c.png"), pattern(100, 3)));
        auto in = base();
        in.images = {img(p("c.png"))};
        BundledExportInput bi;
        bi.appVersion = in.appVersion; bi.layout = in.layout; bi.charts = in.charts;
        bi.analytics = in.analytics; bi.engineProtocol = in.engineProtocol; bi.config = in.config;
        ExportImage ei; ei.sourcePath = p("c.png"); ei.metadata = in.images[0].metadata;
        bi.images = {ei};
        QVERIFY(exportLinked(in, p("cl.resora")).ok());
        QVERIFY(exportBundled(bi, p("cb.resora")).ok());
        Reader a, b;
        QVERIFY(a.open(p("cl.resora")).ok());
        QVERIFY(b.open(p("cb.resora")).ok());
        for (const char *id : {"layout", "charts", "analytics", "config"})
            QCOMPARE(a.info(id).sha256, b.info(id).sha256);
    }

    void destinationWithSourceContentIsRefused()
    {
        const QByteArray a = pattern(400, 9);
        QVERIFY(put(p("same/a.png"), a));
        QVERIFY(put(p("same/dest.resora"), a));  // stands in for an alias of the source
        auto in = base();
        in.images = {img(p("same/a.png"))};
        QCOMPARE(exportLinked(in, p("same/dest.resora")).error, ExportError::InvalidInput);
        BundledExportInput bi;
        ExportImage ei;
        ei.sourcePath = p("same/a.png");
        bi.images = {ei};
        QCOMPARE(exportBundled(bi, p("same/dest.resora")).error, ExportError::InvalidInput);
        QFile f(p("same/dest.resora"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), a);
    }

    void networkSourceIsRefusedAndUncFreeSpaceIsKnown()
    {
        QVERIFY(put(p("net/a.png"), pattern(300, 4)));
        const QString unc = uncOf(p("net/a.png"));
        if (unc.isEmpty())
            QSKIP("loopback administrative share not reachable");
        auto in = base();
        in.images = {img(unc)};
        const auto r = exportLinked(in, p("net/out.resora"));
        QCOMPARE(r.error, ExportError::SourceProblem);
        QVERIFY(r.issues.value(0).message.contains("network"));
        QVERIFY(!QFile::exists(p("net/out.resora")));
        qint64 free = -1;
        QVERIFY(detail::hasRoomFor(QFileInfo(unc).absolutePath(), 1, detail::ExportSeams{}, &free));
        QVERIFY(free > 0);
    }

    void duplicateFilenames()  // 5
    {
        QVERIFY(put(p("d1/x.png"), pattern(50, 1)));
        QVERIFY(put(p("d2/x.png"), pattern(60, 2)));
        auto in = base();
        in.images = {img(p("d1/x.png")), img(p("d2/x.png")), img(p("d1/x.png"))};
        const auto r = exportLinked(in, p("dup.resora"));
        QVERIFY2(r.ok(), qPrintable(r.message));
        QCOMPARE(r.duplicateNames.size(), 1);
        QCOMPARE(r.duplicateNames[0].indexes.size(), 3);
        QVERIFY(!r.duplicateNames[0].samePath);
        Reader rd;
        QVERIFY(rd.open(p("dup.resora")).ok());
        const auto recs = jsonRes(rd, "images-index").value("images").toArray();
        QSet<QString> ids, paths;
        for (const auto &v : recs) {
            QVERIFY(v.toObject().value("linked").toObject().value("name_collision").toBool());
            ids.insert(v.toObject().value("image_id").toString());
            paths.insert(v.toObject().value("linked").toObject().value("path").toString());
        }
        QCOMPARE(ids.size(), 3);
        QCOMPARE(paths.size(), 2);
    }

    void missingUnreadableAndChanged()  // 6, 7, 8
    {
        QVERIFY(put(p("ok.png"), pattern(10, 5)));
        QVERIFY(put(p("mod.png"), pattern(10, 6)));
        QVERIFY(QDir().mkpath(p("adir.png")));
        auto in = base();
        auto m = img(p("mod.png"));
        m.expectedSize = 10;
        m.expectedSha256 = QString::fromLatin1(hexOf(pattern(10, 7)));  // different content, same size
        in.images = {img(p("ok.png")), img(p("gone.png")), img(p("adir.png")), m};
        const auto r = exportLinked(in, p("bad.resora"));
        QCOMPARE(r.error, ExportError::SourceProblem);
        QCOMPARE(r.issues.size(), 3);
        QCOMPARE(r.issues[0].kind, SourceIssue::Missing);
        QCOMPARE(r.issues[1].kind, SourceIssue::Unreadable);
        QCOMPARE(r.issues[2].kind, SourceIssue::Changed);
        QVERIFY(!QFile::exists(p("bad.resora")));
        in.images = {m};
        m.expectedSha256.clear();
        m.expectedSize = 11;  // size differs
        in.images = {m};
        QCOMPARE(exportLinked(in, p("bad.resora")).issues.value(0).kind, SourceIssue::Changed);
        QCOMPARE(tmpLeftovers(dir_.path()), QStringList());
    }

    void relativeAndAbsolutePaths()  // 9
    {
        QVERIFY(put(p("root/sub/r.png"), pattern(20, 1)));
        QVERIFY(put(p("elsewhere/o.png"), pattern(20, 2)));
        auto in = base();
        in.images = {img(p("root/sub/r.png")), img(p("elsewhere/o.png"))};
        in.relativeBase = RelativeBase::Folder;
        in.baseDir = p("root");
        const auto r = exportLinked(in, p("rel.resora"));
        QVERIFY2(r.ok(), qPrintable(r.message));
        QCOMPARE(r.relativeCount, 1);
        Reader rd;
        QVERIFY(rd.open(p("rel.resora")).ok());
        const auto recs = jsonRes(rd, "images-index").value("images").toArray();
        QCOMPARE(recs[0].toObject().value("linked").toObject().value("relative_path").toString(), QString("sub/r.png"));
        QVERIFY(recs[1].toObject().value("linked").toObject().value("relative_path").isNull());  // never "../"
        QVERIFY(QDir::isAbsolutePath(recs[1].toObject().value("linked").toObject().value("path").toString()));
        const auto base = jsonRes(rd, "manifest").value("path_resolution").toObject().value("base").toObject();
        QCOMPARE(base.value("kind").toString(), QString("folder"));
        // document-relative: only when explicitly chosen
        in.relativeBase = RelativeBase::Document;
        QVERIFY(exportLinked(in, p("root/doc.resora")).ok());
        Reader d2;
        QVERIFY(d2.open(p("root/doc.resora")).ok());
        QCOMPARE(jsonRes(d2, "images-index").value("images").toArray()[0].toObject().value("linked").toObject()
                     .value("relative_path").toString(), QString("sub/r.png"));
        QCOMPARE(jsonRes(d2, "manifest").value("path_resolution").toObject().value("base").toObject().value("kind").toString(),
                 QString("document"));
        // invalid inputs
        in.relativeBase = RelativeBase::Folder;
        in.baseDir = p("nonexistent");
        QCOMPARE(exportLinked(in, p("x.resora")).error, ExportError::InvalidInput);
        in.relativeBase = RelativeBase::None;
        in.images = {img(QStringLiteral("rel/path.png"))};
        QCOMPARE(exportLinked(in, p("x.resora")).error, ExportError::InvalidInput);
    }

    void largeCollection()  // 10
    {
        auto in = base();
        QVERIFY(put(p("many/seed.png"), pattern(300, 9)));
        for (int i = 0; i < 1500; ++i)
            in.images.append(img(p("many/seed.png"), "t"));
        const auto r = exportLinked(in, p("large.resora"));
        QVERIFY2(r.ok(), qPrintable(r.message));
        Reader rd;
        QVERIFY(rd.open(p("large.resora")).ok());
        QCOMPARE(rd.resources().size(), 6 + 1500);
        QCOMPARE(jsonRes(rd, "images-index").value("images").toArray().size(), 1500);
    }

    void cancelAndExistingDestination()  // 11, 12
    {
        QVERIFY(put(p("big.png"), pattern(3 << 20, 4)));
        QVERIFY(put(p("keep.resora"), "previous"));
        auto in = base();
        in.images = {img(p("big.png"))};
        for (auto stage : {ExportProgress::Validating, ExportProgress::Writing, ExportProgress::Verifying}) {
            const auto r = exportLinked(in, p("keep.resora"), [&](const ExportProgress &pr) { return pr.stage != stage; });
            QCOMPARE(r.error, ExportError::Cancelled);
            QCOMPARE(tmpLeftovers(dir_.path()), QStringList());
        }
        { QFile f(p("keep.resora")); QVERIFY(f.open(QIODevice::ReadOnly)); QCOMPARE(f.readAll(), QByteArray("previous")); }
        QVERIFY(!QFile::exists(p("cancel.resora")));
        // failure keeps it too
        in.images = {img(p("nope.png"))};
        QCOMPARE(exportLinked(in, p("keep.resora")).error, ExportError::SourceProblem);
        { QFile f(p("keep.resora")); QVERIFY(f.open(QIODevice::ReadOnly)); QCOMPARE(f.readAll(), QByteArray("previous")); }
        // success replaces
        in.images = {img(p("big.png"))};
        int last = 0;
        bool monotonic = true;
        const auto ok = exportLinked(in, p("keep.resora"), [&](const ExportProgress &pr) {
            if (pr.permille < last)
                monotonic = false;
            last = pr.permille;
            return true;
        });
        QVERIFY2(ok.ok(), qPrintable(ok.message));
        QVERIFY(monotonic);
        QCOMPARE(last, 1000);
        Reader rd;
        QVERIFY(rd.open(p("keep.resora")).ok());
        QCOMPARE(tmpLeftovers(dir_.path()), QStringList());
    }

    // Same-size content change + restored mtime AFTER the initial hash: only the final rehash can see it.
    void finalRehashDetectsSameSizeEditWithRestoredMtime()
    {
        const QByteArray orig = pattern(4096, 11);
        QByteArray edited = orig;
        edited[100] = char(edited[100] ^ 0x5A);  // same size, different content
        QVERIFY(put(p("r1.png"), orig));
        QVERIFY(put(p("r2.png"), pattern(2048, 12)));
        QVERIFY(put(p("prev.resora"), "previous"));
        auto in = base();
        in.images = {img(p("r1.png")), img(p("r2.png"))};
        const QDateTime mtime = QFileInfo(p("r1.png")).lastModified();
        bool tampered = false;
        bool sawVerifyAfterTamper = false;
        int last = 0;
        bool monotonic = true, earlyFull = false;
        const auto r = exportLinked(in, p("prev.resora"), [&](const ExportProgress &pr) {
            if (pr.permille < last)
                monotonic = false;
            last = pr.permille;
            if (pr.stage != ExportProgress::Done && pr.permille >= 1000)
                earlyFull = true;
            if (!tampered && pr.stage == ExportProgress::Writing) {  // validation (initial hash) is finished
                QFile f(p("r1.png"));
                if (!f.open(QIODevice::WriteOnly) || f.write(edited) != edited.size())
                    return false;
                f.flush();
                f.setFileTime(mtime, QFileDevice::FileModificationTime);
                f.close();
                tampered = true;
            }
            if (tampered && pr.stage == ExportProgress::Verifying)
                sawVerifyAfterTamper = true;
            return true;
        });
        QVERIFY(tampered);
        QCOMPARE(QFileInfo(p("r1.png")).size(), qint64(orig.size()));
        QCOMPARE(QFileInfo(p("r1.png")).lastModified(), mtime);  // size and mtime are indistinguishable from before
        QCOMPARE(r.error, ExportError::SourceProblem);
        QCOMPARE(r.issues.size(), 1);
        QCOMPARE(r.issues[0].kind, SourceIssue::Changed);
        QCOMPARE(r.issues[0].index, 0);
        QVERIFY(sawVerifyAfterTamper);
        QVERIFY(monotonic);
        QVERIFY(!earlyFull);
        QVERIFY(last < 1000);
        { QFile f(p("prev.resora")); QVERIFY(f.open(QIODevice::ReadOnly)); QCOMPARE(f.readAll(), QByteArray("previous")); }
        QCOMPARE(tmpLeftovers(dir_.path()), QStringList());
    }

    void cancelDuringFinalRehash()
    {
        QVERIFY(put(p("cr.png"), pattern(3 << 20, 13)));
        QVERIFY(put(p("keepcr.resora"), "previous"));
        auto in = base();
        in.images = {img(p("cr.png"))};
        bool inRehash = false;
        const auto r = exportLinked(in, p("keepcr.resora"), [&](const ExportProgress &pr) {
            if (pr.stage == ExportProgress::Verifying && pr.done > 0) {  // bytes of the rehash, not the 0/1 tick
                inRehash = true;
                return false;
            }
            return true;
        });
        QVERIFY(inRehash);
        QCOMPARE(r.error, ExportError::Cancelled);
        { QFile f(p("keepcr.resora")); QVERIFY(f.open(QIODevice::ReadOnly)); QCOMPARE(f.readAll(), QByteArray("previous")); }
        QCOMPARE(tmpLeftovers(dir_.path()), QStringList());
    }

    // Gap (KNOWN_ISSUES 2026-12-24): a source edited AFTER the final rehash but BEFORE the rename must not be
    // published as a verified export. The finalize seam runs exactly in that window: it damages the source
    // (same size, mtime restored) and then performs the real swap. Expected (detect-after-publish): the swap
    // happens, but the export is reported as SourceProblem and the destination is kept, not trusted.
    // A source that another program already holds open for writing cannot be locked, so the post-publish
    // re-check is what catches this edit.
    void sourceEditedBetweenFinalRehashAndRenameIsNotPublished()
    {
        const QByteArray orig = pattern(4096, 21);
        QByteArray edited = orig;
        edited[200] = char(edited[200] ^ 0x3C);  // same size, different content
        QVERIFY(put(p("g1.png"), orig));
        const QDateTime mtime = QFileInfo(p("g1.png")).lastModified();
        auto in = base();
        in.images = {img(p("g1.png"))};
        QFile writer(p("g1.png"));
        QVERIFY(writer.open(QIODevice::ReadWrite));  // open before the export: defeats the source hold
        bool tampered = false;
        detail::ExportSeams seams;
        seams.finalize = [&](const QString &tmp, const QString &target) {
            QFile f(p("g1.png"));
            if (f.open(QIODevice::WriteOnly) && f.write(edited) == edited.size()) {
                f.flush();
                f.setFileTime(mtime, QFileDevice::FileModificationTime);
                f.close();
                tampered = true;
            }
            return finalizeDestination(tmp, target);
        };
        const auto r = detail::exportLinkedWith(in, p("gap.resora"), ExportProgressFn{}, seams);
        QVERIFY(tampered);
        QCOMPARE(QFileInfo(p("g1.png")).size(), qint64(orig.size()));
        QCOMPARE(QFileInfo(p("g1.png")).lastModified(), mtime);
        QCOMPARE(r.error, ExportError::SourceProblem);
        QCOMPARE(r.issues.size(), 1);
        QCOMPARE(r.issues[0].kind, SourceIssue::Changed);
        QVERIFY(QFile::exists(p("gap.resora")));  // detect-after-publish: kept, reported as failed
        QCOMPARE(tmpLeftovers(dir_.path()), QStringList());
    }

    void sourceCannotBeEditedOrDeletedDuringRename()
    {
#ifndef Q_OS_WIN
        QSKIP("Windows share modes");
#endif
        const QByteArray orig = pattern(4096, 27);
        QVERIFY(put(p("i1.png"), orig));
        auto in = base();
        in.images = {img(p("i1.png"))};
        bool wrote = true, removed = true;
        detail::ExportSeams seams;
        seams.finalize = [&](const QString &tmp, const QString &target) {
            wrote = QFile(p("i1.png")).open(QIODevice::ReadWrite);
            removed = QFile::remove(p("i1.png"));
            return finalizeDestination(tmp, target);
        };
        const auto r = detail::exportLinkedWith(in, p("held.resora"), ExportProgressFn{}, seams);
        QVERIFY(!wrote);
        QVERIFY(!removed);
        QCOMPARE(r.error, ExportError::None);
        QVERIFY(QFile(p("i1.png")).open(QIODevice::ReadWrite));  // released afterwards
    }

    // A source edited after verification but before the final re-check and swap must be REFUSED: the
    // destination is never created and the temporary file is removed (nothing is published).
    void sourceEditedBeforeRenameRefusesPublish()
    {
        const QByteArray orig = pattern(4096, 33);
        QByteArray edited = orig;
        edited[100] = char(edited[100] ^ 0x5A);  // same size, different content
        QVERIFY(put(p("h1.png"), orig));
        const QDateTime mtime = QFileInfo(p("h1.png")).lastModified();
        auto in = base();
        in.images = {img(p("h1.png"))};
        bool tampered = false;
        detail::ExportSeams seams;
        seams.beforeFinalize = [&](const QString &) {
            QFile f(p("h1.png"));
            if (f.open(QIODevice::WriteOnly) && f.write(edited) == edited.size()) {
                f.flush();
                f.setFileTime(mtime, QFileDevice::FileModificationTime);
                f.close();
                tampered = true;
            }
        };
        const auto r = detail::exportLinkedWith(in, p("pre.resora"), ExportProgressFn{}, seams);
        QVERIFY(tampered);
        QCOMPARE(r.error, ExportError::SourceProblem);
        QCOMPARE(r.issues.size(), 1);
        QCOMPARE(r.issues[0].kind, SourceIssue::Changed);
        QVERIFY(!QFile::exists(p("pre.resora")));  // refused: destination untouched
        QCOMPARE(tmpLeftovers(dir_.path()), QStringList());
    }

    void sourcesUnchangedAndDestinationNotASource()
    {
        const QByteArray d = pattern(400, 8);
        QVERIFY(put(p("u.png"), d));
        auto in = base();
        in.images = {img(p("u.png"))};
        QVERIFY(exportLinked(in, p("u.resora")).ok());
        QFile f(p("u.png"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), d);
        f.close();
        QCOMPARE(exportLinked(in, p("u.png")).error, ExportError::InvalidInput);
    }

    void earlierLeftoversAreReportedAndUntouched()
    {
        QVERIFY(put(p("lo/src.png"), pattern(64, 5)));
        auto in = base();
        in.images = {img(p("lo/src.png"))};
        QVERIFY(put(p("lo/out.resora.1234abcd.tmp"), "old export"));
        QVERIFY(put(p("lo/other.resora.1234abcd.tmp"), "another destination"));
        const auto r = exportLinked(in, p("lo/out.resora"));
        QVERIFY2(r.ok(), qPrintable(r.message));
        QVERIFY2(r.message.contains("out.resora.1234abcd.tmp"), qPrintable(r.message));
        QVERIFY(!r.message.contains("other.resora"));
        QFile f(p("lo/out.resora.1234abcd.tmp"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), QByteArray("old export"));
    }
};

QTEST_APPLESS_MAIN(TstLinkedExport)
#include "tst_linkedexport.moc"
