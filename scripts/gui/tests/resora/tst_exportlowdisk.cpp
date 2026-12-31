// Low-disk and storage-failure reliability tests for Bundled and Linked export (Phase 7).
// Failures are injected through detail::ExportSeams (simulated capacity, damaged temp file, scripted
// replacement), never by filling a real disk. Temporary data only; links resora_format + QtTest.
#include "resora/bundledexport.h"
#include "resora/destinationfinalizer.h"
#include "resora/exportinternal.h"
#include "resora/exportseams.h"
#include "resora/linkedexport.h"
#include "resora/resorawriter.h"
#include "resora/storageerror.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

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

QByteArray slurp(const QString &p)
{
    QFile f(p);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<missing>");
}

// Names of everything in `dir` (no . or ..), sorted: the exact folder contents.
QStringList entries(const QString &dir)
{
    QStringList e = QDir(dir).entryList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
    e.sort();
    return e;
}

// Records every progress event; never cancels.
struct Recorder
{
    QList<ExportProgress> events;
    ExportProgressFn fn()
    {
        return [this](const ExportProgress &p) {
            events.append(p);
            return true;
        };
    }
    bool saw(ExportProgress::Stage s) const
    {
        for (const ExportProgress &p : events)
            if (p.stage == s)
                return true;
        return false;
    }
    bool sawDone() const { return saw(ExportProgress::Done); }
    int maxPermille() const
    {
        int m = 0;
        for (const ExportProgress &p : events)
            m = qMax(m, p.permille);
        return m;
    }
};

// Scripted destination swap for the finalizer seam: the replace step renames the old file to the backup
// name, removes the temp (as if lost) and reports ReplaceFileW 1177; the restore step fails. The old
// content then survives only under the backup name, and the state is uncertain.
FinalizeResult uncertainSwap(const QString &tmp, const QString &target)
{
    detail::FinalizeOps o;
    o.attempts = 1;
    o.moveNew = [](const QString &from, const QString &to) -> unsigned long {
        return QFile::exists(to) ? 183ul : (QFile::rename(from, to) ? 0ul : 5ul);
    };
    o.replace = [](const QString &dst, const QString &src, const QString &bak) -> unsigned long {
        QFile::rename(dst, bak);
        QFile::remove(src);
        return 1177ul;
    };
    o.restore = [](const QString &, const QString &) -> unsigned long { return 5ul; };
    return detail::finalizeWith(o, tmp, target);
}

// Uncertain state with BOTH files alive: the old content sits under the backup name, the verified new
// export is still the temp file, and the restore fails. Nothing may be deleted by the caller.
FinalizeResult uncertainKeepsTemp(const QString &tmp, const QString &target)
{
    detail::FinalizeOps o;
    o.attempts = 1;
    o.moveNew = [](const QString &from, const QString &to) -> unsigned long {
        return QFile::exists(to) ? 183ul : (QFile::rename(from, to) ? 0ul : 5ul);
    };
    o.replace = [](const QString &dst, const QString &, const QString &bak) -> unsigned long {
        QFile::rename(dst, bak);
        return 1177ul;
    };
    o.restore = [](const QString &, const QString &) -> unsigned long { return 5ul; };
    return detail::finalizeWith(o, tmp, target);
}

// Records the OS operations the finalizer attempts; the flush step returns a scripted outcome.
struct SwapProbe
{
    int moveNew = 0, replace = 0, restore = 0;
    detail::FinalizeOps ops(detail::FlushResult flushResult)
    {
        detail::FinalizeOps o;
        o.attempts = 1;
        o.flush = [flushResult](const QString &) { return flushResult; };
        o.moveNew = [this](const QString &from, const QString &to) -> unsigned long {
            ++moveNew;
            return QFile::exists(to) ? 183ul : (QFile::rename(from, to) ? 0ul : 5ul);
        };
        o.replace = [this](const QString &dst, const QString &src, const QString &bak) -> unsigned long {
            ++replace;
            return (QFile::rename(dst, bak) && QFile::rename(src, dst)) ? 0ul : 5ul;
        };
        o.restore = [this](const QString &, const QString &) -> unsigned long {
            ++restore;
            return 5ul;
        };
        return o;
    }
};

// Replace is refused and nothing changes on disk (documented 1176 shape): clean failure.
FinalizeResult refusedSwap(const QString &tmp, const QString &target)
{
    detail::FinalizeOps o;
    o.attempts = 1;
    o.moveNew = [](const QString &from, const QString &to) -> unsigned long {
        return QFile::exists(to) ? 183ul : (QFile::rename(from, to) ? 0ul : 5ul);
    };
    o.replace = [](const QString &, const QString &, const QString &) -> unsigned long { return 1176ul; };
    o.restore = o.moveNew;
    return detail::finalizeWith(o, tmp, target);
}

// A volume with plenty of room (the real disk is never measured by these tests).
detail::ExportSeams roomy()
{
    detail::ExportSeams s;
    s.availableBytes = [](const QString &) -> qint64 { return qint64(1) << 40; };
    return s;
}

}  // namespace

class TstExportLowDisk : public QObject
{
    Q_OBJECT
    std::unique_ptr<QTemporaryDir> dir_;  // one fresh directory per test: no shared filesystem state
    QString p(const QString &n) const { return dir_->filePath(n); }
    // Every case starts with an empty destination folder so exact folder listings stay meaningful.
    void resetOut() { QDir(p(QStringLiteral("out"))).removeRecursively(); QDir().mkpath(p(QStringLiteral("out"))); }

    BundledExportInput bundledBase(const QList<ExportImage> &imgs) const
    {
        BundledExportInput in;
        in.appVersion = QStringLiteral("test");
        in.layout = QJsonObject{{"active_view", "dashboard"}};
        in.charts = QJsonArray{QJsonObject{{"id", "c1"}, {"kind", "bar"}, {"series", QJsonArray()}}};
        in.analytics = QJsonObject{{"total", 1}};
        in.engineProtocol = 1;
        in.config = QJsonObject{{"recursive", true}};
        in.images = imgs;
        return in;
    }
    ExportImage bundledImg(const QString &path) const
    {
        ExportImage e;
        e.sourcePath = path;
        e.metadata = QJsonObject{{"format", "PNG"}, {"width", 1}, {"height", 1}, {"file_size", 0}, {"status", "ok"}};
        return e;
    }
    LinkedExportInput linkedBase(const QList<LinkedImage> &imgs) const
    {
        LinkedExportInput in;
        in.appVersion = QStringLiteral("test");
        in.layout = QJsonObject{{"active_view", "dashboard"}};
        in.charts = QJsonArray{QJsonObject{{"id", "c1"}, {"kind", "bar"}}};
        in.analytics = QJsonObject{{"total", 1}};
        in.engineProtocol = 1;
        in.config = QJsonObject{{"recursive", true}};
        in.images = imgs;
        return in;
    }
    LinkedImage linkedImg(const QString &path) const
    {
        LinkedImage e;
        e.sourcePath = path;
        e.metadata = QJsonObject{{"format", "PNG"}, {"width", 640}, {"height", 480}, {"file_size", 1}, {"status", "ok"}};
        return e;
    }

private slots:
    void init()
    {
        dir_ = std::make_unique<QTemporaryDir>();
        QVERIFY(dir_->isValid());
    }
    void cleanup() { dir_.reset(); }

    // ---------------- Bundled ----------------

    void bundledInsufficientSpaceDetectedBeforeWriting()
    {
        resetOut();
        QVERIFY(put(p("src/a.png"), pattern(1 << 20, 1)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();
        seams.availableBytes = [](const QString &) -> qint64 { return 0; };
        Recorder rec;
        const auto in = bundledBase({bundledImg(p("src/a.png"))});
        const auto r = detail::exportBundledWith(in, p("out/keep.resora"), rec.fn(), seams);
        QCOMPARE(r.error, ExportError::InsufficientStorage);
        QVERIFY(!rec.saw(ExportProgress::Writing));  // refused before any byte was written
        QCOMPARE(slurp(p("out/keep.resora")), QByteArray("previous"));
        QCOMPARE(entries(p("out")), QStringList{"keep.resora"});
    }

    void bundledStorageExhaustedDuringPayloadWriting()
    {
        resetOut();
        QVERIFY(put(p("src/big.png"), pattern(4 << 20, 2)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();  // pre-check passes, the device then runs out
        seams.writeLimit = 1 << 20;
        Recorder rec;
        const auto r = detail::exportBundledWith(bundledBase({bundledImg(p("src/big.png"))}), p("out/keep.resora"),
                                                 rec.fn(), seams);
        QCOMPARE(r.error, ExportError::InsufficientStorage);
        QVERIFY(rec.saw(ExportProgress::Writing));
        QVERIFY(rec.maxPermille() < 1000);
        QVERIFY(!rec.sawDone());
        QCOMPARE(slurp(p("out/keep.resora")), QByteArray("previous"));
        QCOMPARE(entries(p("out")), QStringList{"keep.resora"});  // partial temp removed
    }

    void bundledStorageExhaustedInTrailer()
    {
        resetOut();
        QVERIFY(put(p("src/t.png"), pattern(64 << 10, 3)));
        const auto in = bundledBase({bundledImg(p("src/t.png"))});
        const auto probe = detail::exportBundledWith(in, p("out/probe.resora"), {}, roomy());
        QVERIFY2(probe.ok(), qPrintable(probe.message));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();
        seams.writeLimit = probe.fileBytes - 1;  // everything fits except the last bytes (trailer)
        Recorder rec;
        const auto r = detail::exportBundledWith(in, p("out/keep.resora"), rec.fn(), seams);
        QCOMPARE(r.error, ExportError::InsufficientStorage);
        QVERIFY(!rec.sawDone());
        QVERIFY(rec.maxPermille() < 1000);
        QCOMPARE(slurp(p("out/keep.resora")), QByteArray("previous"));
        QCOMPARE(entries(p("out")), (QStringList{"keep.resora", "probe.resora"}));
    }

    void bundledSilentDataLossCaughtByVerification()
    {
        resetOut();
        QVERIFY(put(p("src/v.png"), pattern(256 << 10, 4)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();
        seams.afterWrite = [](const QString &tmp) { QFile::resize(tmp, QFileInfo(tmp).size() / 2); };
        Recorder rec;
        const auto r = detail::exportBundledWith(bundledBase({bundledImg(p("src/v.png"))}), p("out/keep.resora"),
                                                 rec.fn(), seams);
        QCOMPARE(r.error, ExportError::VerifyFailed);
        QVERIFY(!rec.sawDone());
        QCOMPARE(slurp(p("out/keep.resora")), QByteArray("previous"));
        QCOMPARE(entries(p("out")), QStringList{"keep.resora"});
    }

    void bundledCleanReplaceRefusalKeepsPrevious()
    {
        resetOut();
        QVERIFY(put(p("src/r.png"), pattern(32 << 10, 5)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();
        seams.finalize = refusedSwap;
        Recorder rec;
        const auto r = detail::exportBundledWith(bundledBase({bundledImg(p("src/r.png"))}), p("out/keep.resora"),
                                                 rec.fn(), seams);
        QCOMPARE(r.error, ExportError::FinalizeFailed);
        QVERIFY(!rec.sawDone());
        QVERIFY(rec.maxPermille() < 1000);
        QCOMPARE(slurp(p("out/keep.resora")), QByteArray("previous"));
        QCOMPARE(entries(p("out")), QStringList{"keep.resora"});  // temp removed: state was clean
    }

    void bundledUncertainReplaceKeepsEverySurvivingFile()
    {
        resetOut();
        QVERIFY(put(p("src/u.png"), pattern(32 << 10, 6)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();
        seams.finalize = uncertainSwap;
        Recorder rec;
        const auto r = detail::exportBundledWith(bundledBase({bundledImg(p("src/u.png"))}), p("out/keep.resora"),
                                                 rec.fn(), seams);
        QCOMPARE(r.error, ExportError::FinalizeFailed);
        QVERIFY(r.message.contains(QStringLiteral("Nothing was deleted")) || r.message.contains(QStringLiteral("unexpected")));
        QVERIFY(!rec.sawDone());
        // The old content was never deleted: it survives under the backup name.
        const QStringList left = entries(p("out"));
        QCOMPARE(left.size(), 1);
        QVERIFY(left.first().startsWith(QStringLiteral("keep.resora.")));
        QCOMPARE(slurp(p("out/") + left.first()), QByteArray("previous"));
    }

    void bundledSuccessAfterFailuresLeavesOnlyDestination()
    {
        resetOut();
        QVERIFY(put(p("src/s.png"), pattern(32 << 10, 7)));
        QVERIFY(put(p("out/fresh.resora"), "previous"));
        Recorder rec;
        const auto r = detail::exportBundledWith(bundledBase({bundledImg(p("src/s.png"))}), p("out/fresh.resora"),
                                                 rec.fn(), roomy());
        QVERIFY2(r.ok(), qPrintable(r.message));
        QVERIFY(rec.sawDone());
        QCOMPARE(rec.events.last().stage, ExportProgress::Done);
        QCOMPARE(rec.events.last().permille, 1000);
        QCOMPARE(rec.events.first(rec.events.size() - 1).size() > 0, true);
        for (int i = 0; i + 1 < rec.events.size(); ++i)
            QVERIFY(rec.events[i].permille < 1000);  // 100% only with the final Done event
        QCOMPARE(entries(p("out")), QStringList{"fresh.resora"});
    }

    // ---------------- Linked ----------------

    void linkedNeedsOnlyContainerSpaceNotImageBytes()
    {
        resetOut();
        // Same tight volume: Bundled must store ~16 MiB of images and is refused; Linked stores none.
        QVERIFY(put(p("src/l1.png"), pattern(8 << 20, 8)));
        QVERIFY(put(p("src/l2.png"), pattern(8 << 20, 9)));
        auto seams = roomy();
        seams.reserveBytes = 1 << 20;
        seams.availableBytes = [](const QString &) -> qint64 { return 2 << 20; };
        const QList<ExportImage> bImgs{bundledImg(p("src/l1.png")), bundledImg(p("src/l2.png"))};
        QCOMPARE(detail::exportBundledWith(bundledBase(bImgs), p("out/b.resora"), {}, seams).error,
                 ExportError::InsufficientStorage);
        QCOMPARE(entries(p("out")), QStringList());
        Recorder rec;
        const auto r = detail::exportLinkedWith(linkedBase({linkedImg(p("src/l1.png")), linkedImg(p("src/l2.png"))}),
                                                p("out/l.resora"), rec.fn(), seams);
        QVERIFY2(r.ok(), qPrintable(r.message));
        QCOMPARE(r.fileBytes < (1u << 20), true);  // container is metadata only
        QCOMPARE(entries(p("out")), QStringList{"l.resora"});
        QCOMPARE(QFileInfo(p("src/l1.png")).size(), qint64(8 << 20));  // sources untouched
    }

    void linkedInsufficientSpaceDetectedBeforeWriting()
    {
        resetOut();
        QVERIFY(put(p("src/x.png"), pattern(64 << 10, 10)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();
        seams.availableBytes = [](const QString &) -> qint64 { return 0; };
        Recorder rec;
        const auto r = detail::exportLinkedWith(linkedBase({linkedImg(p("src/x.png"))}), p("out/keep.resora"),
                                                rec.fn(), seams);
        QCOMPARE(r.error, ExportError::InsufficientStorage);
        QVERIFY(!rec.saw(ExportProgress::Writing));
        QCOMPARE(slurp(p("out/keep.resora")), QByteArray("previous"));
        QCOMPARE(entries(p("out")), QStringList{"keep.resora"});
    }

    void linkedStorageExhaustedDuringWriting()
    {
        resetOut();
        QVERIFY(put(p("src/w.png"), pattern(64 << 10, 11)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        LinkedImage thumbed = linkedImg(p("src/w.png"));
        thumbed.thumbnail = pattern(512 << 10, 12);  // container big enough to exhaust mid-stream
        auto seams = roomy();
        seams.writeLimit = 128 << 10;
        Recorder rec;
        const auto r = detail::exportLinkedWith(linkedBase({thumbed}), p("out/keep.resora"), rec.fn(), seams);
        QCOMPARE(r.error, ExportError::InsufficientStorage);
        QVERIFY(rec.maxPermille() < 1000);
        QVERIFY(!rec.sawDone());
        QCOMPARE(slurp(p("out/keep.resora")), QByteArray("previous"));
        QCOMPARE(entries(p("out")), QStringList{"keep.resora"});
    }

    void linkedSilentDataLossCaughtByVerification()
    {
        resetOut();
        QVERIFY(put(p("src/y.png"), pattern(64 << 10, 13)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();
        seams.afterWrite = [](const QString &tmp) { QFile::resize(tmp, QFileInfo(tmp).size() - 10); };
        Recorder rec;
        const auto r = detail::exportLinkedWith(linkedBase({linkedImg(p("src/y.png"))}), p("out/keep.resora"),
                                                rec.fn(), seams);
        QCOMPARE(r.error, ExportError::VerifyFailed);
        QVERIFY(!rec.sawDone());
        QCOMPARE(slurp(p("out/keep.resora")), QByteArray("previous"));
        QCOMPARE(entries(p("out")), QStringList{"keep.resora"});
    }

    void linkedReplaceRefusalKeepsPrevious()
    {
        resetOut();
        QVERIFY(put(p("src/z.png"), pattern(64 << 10, 14)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();
        seams.finalize = refusedSwap;
        Recorder rec;
        const auto r = detail::exportLinkedWith(linkedBase({linkedImg(p("src/z.png"))}), p("out/keep.resora"),
                                                rec.fn(), seams);
        QCOMPARE(r.error, ExportError::FinalizeFailed);
        QVERIFY(!rec.sawDone());
        QCOMPARE(slurp(p("out/keep.resora")), QByteArray("previous"));
        QCOMPARE(entries(p("out")), QStringList{"keep.resora"});
    }

    void linkedUncertainReplaceKeepsEverySurvivingFile()
    {
        resetOut();
        QVERIFY(put(p("src/q.png"), pattern(64 << 10, 15)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();
        seams.finalize = uncertainSwap;
        Recorder rec;
        const auto r = detail::exportLinkedWith(linkedBase({linkedImg(p("src/q.png"))}), p("out/keep.resora"),
                                                rec.fn(), seams);
        QCOMPARE(r.error, ExportError::FinalizeFailed);
        QVERIFY(!rec.sawDone());
        const QStringList left = entries(p("out"));
        QCOMPARE(left.size(), 1);
        QCOMPARE(slurp(p("out/") + left.first()), QByteArray("previous"));
    }

    // ---------------- Source growth after the free-space estimate ----------------

    void bundledSourceGrowingAfterPreflightIsRejectedBeforeOverrun()
    {
        resetOut();
        QVERIFY(put(p("src/g.png"), pattern(1 << 20, 20)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();
        // The estimate is taken first; the source grows while the free-space check runs.
        seams.availableBytes = [&](const QString &) -> qint64 {
            QFile f(p("src/g.png"));
            if (f.open(QIODevice::Append))
                f.write(pattern(2 << 20, 21));
            return qint64(1) << 40;
        };
        bool hookReached = false;  // afterWrite runs only once the Writer finished; the byte budget must stop it first
        seams.afterWrite = [&](const QString &) { hookReached = true; };
        Recorder rec;
        const auto r = detail::exportBundledWith(bundledBase({bundledImg(p("src/g.png"))}), p("out/keep.resora"),
                                                 rec.fn(), seams);
        QCOMPARE(r.error, ExportError::SourceProblem);  // not reported as a disk-space problem
        QCOMPARE(r.issues.size(), 1);
        QCOMPARE(r.issues.first().kind, SourceIssue::Changed);
        QVERIFY2(!hookReached, "write completed: the byte budget did not stop the overrun");
        QVERIFY(rec.saw(ExportProgress::Writing));       // the write started...
        QVERIFY(!rec.saw(ExportProgress::Verifying));    // ...and never reached post-write verification
        QVERIFY(!rec.saw(ExportProgress::Finalizing));
        QVERIFY(!rec.sawDone());
        QVERIFY(rec.maxPermille() < 1000);
        QCOMPARE(slurp(p("out/keep.resora")), QByteArray("previous"));
        QCOMPARE(entries(p("out")), QStringList{"keep.resora"});
    }

    void bundledSourceGrowingDuringWritingIsRejected()
    {
        resetOut();
        QVERIFY(put(p("src/h.png"), pattern(4 << 20, 22)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        bool grown = false;
        Recorder rec;
        const ExportProgressFn grow = [&](const ExportProgress &pr) {
            rec.events.append(pr);
            if (pr.stage == ExportProgress::Writing && !grown) {
                grown = true;
                QFile f(p("src/h.png"));
                if (f.open(QIODevice::Append))
                    f.write(pattern(2 << 20, 23));
            }
            return true;
        };
        bool hookReached = false;
        auto seams = roomy();
        seams.afterWrite = [&](const QString &) { hookReached = true; };
        const auto r = detail::exportBundledWith(bundledBase({bundledImg(p("src/h.png"))}), p("out/keep.resora"), grow, seams);
        QVERIFY(grown);
        QCOMPARE(r.error, ExportError::SourceProblem);
        QCOMPARE(r.issues.size(), 1);
        QVERIFY2(!hookReached, "write completed: the byte budget did not stop the overrun");
        QVERIFY(!rec.saw(ExportProgress::Verifying));
        QVERIFY(!rec.saw(ExportProgress::Finalizing));
        QVERIFY(!rec.sawDone());
        QVERIFY(rec.maxPermille() < 1000);
        QCOMPARE(slurp(p("out/keep.resora")), QByteArray("previous"));
        QCOMPARE(entries(p("out")), QStringList{"keep.resora"});
    }

    void linkedSourceGrowingAfterPreflightIsRejected()
    {
        resetOut();
        QVERIFY(put(p("src/k.png"), pattern(64 << 10, 24)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();
        seams.availableBytes = [&](const QString &) -> qint64 {
            QFile f(p("src/k.png"));
            if (f.open(QIODevice::Append))
                f.write(pattern(1 << 10, 25));
            return qint64(1) << 40;
        };
        Recorder rec;
        const auto r = detail::exportLinkedWith(linkedBase({linkedImg(p("src/k.png"))}), p("out/keep.resora"), rec.fn(), seams);
        QCOMPARE(r.error, ExportError::SourceProblem);
        QVERIFY(!rec.sawDone());
        QVERIFY(rec.maxPermille() < 1000);
        QCOMPARE(slurp(p("out/keep.resora")), QByteArray("previous"));
        QCOMPARE(entries(p("out")), QStringList{"keep.resora"});
    }

    // ---------------- Uncertain replacement keeps both files ----------------

    void bundledUncertainReplaceKeepsTempAndBackup()
    {
        resetOut();
        QVERIFY(put(p("src/m.png"), pattern(32 << 10, 26)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();
        seams.finalize = uncertainKeepsTemp;
        Recorder rec;
        const auto r = detail::exportBundledWith(bundledBase({bundledImg(p("src/m.png"))}), p("out/keep.resora"), rec.fn(), seams);
        QCOMPARE(r.error, ExportError::FinalizeFailed);
        QVERIFY(!rec.sawDone());
        QVERIFY(rec.maxPermille() < 1000);
        QCOMPARE(entries(p("out")).size(), 2);  // backup (old) + temp (verified new): nothing deleted
        int old = 0, fresh = 0;
        for (const QString &n : entries(p("out"))) {
            const QByteArray d = slurp(p("out/") + n);
            if (d == "previous")
                ++old;
            else if (d.size() > 100)
                ++fresh;
        }
        QCOMPARE(old, 1);
        QCOMPARE(fresh, 1);
    }

    void linkedUncertainReplaceKeepsTempAndBackup()
    {
        resetOut();
        QVERIFY(put(p("src/n.png"), pattern(32 << 10, 27)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();
        seams.finalize = uncertainKeepsTemp;
        Recorder rec;
        const auto r = detail::exportLinkedWith(linkedBase({linkedImg(p("src/n.png"))}), p("out/keep.resora"), rec.fn(), seams);
        QCOMPARE(r.error, ExportError::FinalizeFailed);
        QVERIFY(!rec.sawDone());
        QVERIFY(rec.maxPermille() < 1000);
        QCOMPARE(entries(p("out")).size(), 2);
    }

    // ---------------- Finalizer flush seam ----------------

    // Simulated transient sharing lock (ERROR_SHARING_VIOLATION 32, the kind an antivirus scan causes):
    // the finalizer retries and succeeds once the lock is gone. Not a real antivirus test.
    void finalizerTransientSharingLockRetriesThenSucceeds()
    {
        QVERIFY(put(p("t.resora.bbbb.tmp"), "new"));
        int calls = 0;
        detail::FinalizeOps o;
        o.attempts = 4;
        o.flush = [](const QString &) { return detail::FlushResult{0, false}; };
        o.moveNew = [&](const QString &from, const QString &to) -> unsigned long {
            ++calls;
            if (calls <= 2)
                return 32ul;  // locked twice
            return QFile::rename(from, to) ? 0ul : 5ul;
        };
        o.replace = [](const QString &, const QString &, const QString &) -> unsigned long { return 1176ul; };
        o.restore = o.moveNew;
        const auto r = detail::finalizeWith(o, p("t.resora.bbbb.tmp"), p("t.resora"));
        QVERIFY(r.ok());
        QCOMPARE(calls, 3);
        QCOMPARE(slurp(p("t.resora")), QByteArray("new"));
        QCOMPARE(entries(p(".")), (QStringList{"t.resora"}));
    }

    // Lock never released: the finalizer gives up after its attempts, reports DestinationLocked, and
    // leaves the temp file in place (nothing was moved).
    void finalizerPersistentSharingLockKeepsTemp()
    {
        QVERIFY(put(p("u.resora.cccc.tmp"), "new"));
        int calls = 0;
        detail::FinalizeOps o;
        o.attempts = 3;
        o.flush = [](const QString &) { return detail::FlushResult{0, false}; };
        o.moveNew = [&](const QString &, const QString &) -> unsigned long {
            ++calls;
            return 32ul;
        };
        o.replace = [](const QString &, const QString &, const QString &) -> unsigned long { return 1176ul; };
        o.restore = o.moveNew;
        const auto r = detail::finalizeWith(o, p("u.resora.cccc.tmp"), p("u.resora"));
        QCOMPARE(r.status, FinalizeStatus::DestinationLocked);
        QCOMPARE(calls, 3);
        QCOMPARE(slurp(p("u.resora.cccc.tmp")), QByteArray("new"));
        QVERIFY(!QFile::exists(p("u.resora")));
    }

    void finalizerFlushOpenFailureMovesNothing()
    {
        QVERIFY(put(p("d.resora"), "old"));
        QVERIFY(put(p("d.resora.aaaa.tmp"), "new"));
        SwapProbe probe;
        const auto r = detail::finalizeWith(probe.ops({5, true}), p("d.resora.aaaa.tmp"), p("d.resora"));
        QCOMPARE(r.status, FinalizeStatus::Failed);
        QCOMPARE(r.osError, 5ul);
        QVERIFY(r.message.contains(QStringLiteral("open")));
        QCOMPARE(probe.moveNew + probe.replace + probe.restore, 0);
        QCOMPARE(slurp(p("d.resora")), QByteArray("old"));
        QCOMPARE(slurp(p("d.resora.aaaa.tmp")), QByteArray("new"));
        QCOMPARE(entries(p(".")), (QStringList{"d.resora", "d.resora.aaaa.tmp"}));
    }

    void finalizerFlushFailureMovesNothing()
    {
        QVERIFY(put(p("d.resora"), "old"));
        QVERIFY(put(p("d.resora.bbbb.tmp"), "new"));
        SwapProbe probe;
        const auto r = detail::finalizeWith(probe.ops({1117, false}), p("d.resora.bbbb.tmp"), p("d.resora"));
        QCOMPARE(r.status, FinalizeStatus::Failed);
        QCOMPARE(r.osError, 1117ul);
        QVERIFY(r.message.contains(QStringLiteral("flush")));
        QCOMPARE(probe.moveNew + probe.replace + probe.restore, 0);
        QCOMPARE(slurp(p("d.resora")), QByteArray("old"));
        QCOMPARE(slurp(p("d.resora.bbbb.tmp")), QByteArray("new"));
        QCOMPARE(entries(p(".")), (QStringList{"d.resora", "d.resora.bbbb.tmp"}));
    }

    void finalizerSuccessfulFlushContinuesIntoReplacement()
    {
        QVERIFY(put(p("d.resora"), "old"));
        QVERIFY(put(p("d.resora.cccc.tmp"), "new"));
        SwapProbe probe;
        const auto r = detail::finalizeWith(probe.ops({0, false}), p("d.resora.cccc.tmp"), p("d.resora"));
        QVERIFY2(r.ok(), qPrintable(r.message));
        QCOMPARE(probe.replace, 1);
        QCOMPARE(slurp(p("d.resora")), QByteArray("new"));
        QVERIFY(!QFile::exists(p("d.resora.cccc.tmp")));
    }

    // Export level: a flush failure inside the real finalizer (via the existing finalize seam). The finalizer
    // reports a clean failure (keepTemp=false), so the export removes its temp file; the old destination stays.
    void bundledExportFlushFailureKeepsDestinationAndRemovesTemp()
    {
        resetOut();
        QVERIFY(put(p("src/f.png"), pattern(32 << 10, 30)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();
        int swaps = 0;
        seams.finalize = [&](const QString &tmp, const QString &target) {
            detail::FinalizeOps o;
            o.attempts = 1;
            o.flush = [](const QString &) { return detail::FlushResult{1117, false}; };
            const auto count = [&]() -> unsigned long { ++swaps; return 5ul; };
            o.moveNew = [&](const QString &, const QString &) { return count(); };
            o.replace = [&](const QString &, const QString &, const QString &) { return count(); };
            o.restore = [&](const QString &, const QString &) { return count(); };
            return detail::finalizeWith(o, tmp, target);
        };
        Recorder rec;
        const auto r = detail::exportBundledWith(bundledBase({bundledImg(p("src/f.png"))}), p("out/keep.resora"), rec.fn(), seams);
        QVERIFY(!r.ok());
        QCOMPARE(r.error, ExportError::FinalizeFailed);
        QVERIFY(r.message.contains(QStringLiteral("flush")));
        QCOMPARE(swaps, 0);  // nothing was moved
        QVERIFY(!rec.sawDone());
        QVERIFY(rec.maxPermille() < 1000);
        QCOMPARE(slurp(p("out/keep.resora")), QByteArray("previous"));
        QCOMPARE(entries(p("out")), QStringList{"keep.resora"});  // export cleanup removed the temp
    }

    // ---------------- OS error classification (ERROR_DISK_FULL / ERROR_HANDLE_DISK_FULL) ----------------

    void diskFullCodesAreOnlyTheSpaceCodes()
    {
        QVERIFY(isDiskFullError(112));  // ERROR_DISK_FULL
        QVERIFY(isDiskFullError(39));   // ERROR_HANDLE_DISK_FULL
        QVERIFY(!isDiskFullError(5));   // ERROR_ACCESS_DENIED
        QVERIFY(!isDiskFullError(32));  // ERROR_SHARING_VIOLATION
        QVERIFY(!isDiskFullError(0));
        QVERIFY(failureCodeFromLastError() != 0);
    }

    void writerMapsDiskFullWriteErrorToOutOfSpace()
    {
        for (const quint32 code : {quint32(112), quint32(39)}) {
            resetOut();
            Writer w;
            QVERIFY(w.addBytes(QStringLiteral("a"), 1, pattern(4096, 4)).ok());
            detail::WriterLimit::setFault(w, code);
            const Result r = w.write(p("out/w.resora"));
            QCOMPARE(r.error, Error::OutOfSpace);
            QVERIFY(!r.ok());
            QVERIFY(!QFile::exists(p("out/w.resora")));  // target never created
            QCOMPARE(entries(p("out")), QStringList());   // temp file removed
        }
    }

    void writerKeepsOtherOsErrorsAsWriteFailed()
    {
        resetOut();
        Writer w;
        QVERIFY(w.addBytes(QStringLiteral("a"), 1, pattern(4096, 5)).ok());
        detail::WriterLimit::setFault(w, 5);  // ERROR_ACCESS_DENIED: not a space problem
        const Result r = w.write(p("out/w.resora"));
        QCOMPARE(r.error, Error::WriteFailed);
        QCOMPARE(entries(p("out")), QStringList());
    }

    void bundledDiskFullDuringWriteIsInsufficientStorage()
    {
        resetOut();
        QVERIFY(put(p("src/d.png"), pattern(64 << 10, 17)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();  // pre-check passes; the OS then reports a full disk on write
        seams.writeFaultCode = 112;
        Recorder rec;
        const auto r = detail::exportBundledWith(bundledBase({bundledImg(p("src/d.png"))}), p("out/keep.resora"),
                                                 rec.fn(), seams);
        QCOMPARE(r.error, ExportError::InsufficientStorage);
        QVERIFY(!rec.sawDone());
        QCOMPARE(slurp(p("out/keep.resora")), QByteArray("previous"));
        QCOMPARE(entries(p("out")), QStringList{"keep.resora"});
    }

    void linkedDiskFullDuringWriteIsInsufficientStorage()
    {
        resetOut();
        QVERIFY(put(p("src/e.png"), pattern(64 << 10, 18)));
        QVERIFY(put(p("out/keep.resora"), "previous"));
        auto seams = roomy();
        seams.writeFaultCode = 39;  // ERROR_HANDLE_DISK_FULL
        const auto r = detail::exportLinkedWith(linkedBase({linkedImg(p("src/e.png"))}), p("out/keep.resora"), {}, seams);
        QCOMPARE(r.error, ExportError::InsufficientStorage);
        QCOMPARE(slurp(p("out/keep.resora")), QByteArray("previous"));
        QCOMPARE(entries(p("out")), QStringList{"keep.resora"});
    }

    void linkedDistinctErrorCodesPerFailure()
    {
        resetOut();
        // Cancel, space and verification failures must stay distinguishable for the UI.
        QVERIFY(put(p("src/d.png"), pattern(64 << 10, 16)));
        const auto in = linkedBase({linkedImg(p("src/d.png"))});
        auto cancel = roomy();
        const auto c = detail::exportLinkedWith(in, p("out/d.resora"),
                                                [](const ExportProgress &pr) { return pr.stage != ExportProgress::Writing; },
                                                cancel);
        QCOMPARE(c.error, ExportError::Cancelled);
        auto space = roomy();
        space.writeLimit = 1;
        const auto s = detail::exportLinkedWith(in, p("out/d.resora"), {}, space);
        QCOMPARE(s.error, ExportError::InsufficientStorage);
        auto verify = roomy();
        verify.afterWrite = [](const QString &tmp) { QFile::resize(tmp, 16); };
        const auto v = detail::exportLinkedWith(in, p("out/d.resora"), {}, verify);
        QCOMPARE(v.error, ExportError::VerifyFailed);
        QCOMPARE(entries(p("out")), QStringList());
    }
};

QTEST_APPLESS_MAIN(TstExportLowDisk)
#include "tst_exportlowdisk.moc"
