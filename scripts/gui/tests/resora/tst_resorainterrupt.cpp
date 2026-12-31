// Phase 7 software simulations of what needs real hardware/software to reproduce for real:
//  * antivirus / indexer locks: real Windows handles (CreateFileW) with restrictive share modes;
//  * interrupted export / open: this binary re-launches itself as a child ("--helper ..."), the child
//    parks at a chosen point and is killed. A process kill is NOT a power loss: the OS stays up and
//    its write cache is still flushed, so nothing here says anything about durability on power loss.
// Temporary data only; links resora_format + QtTest.
#include "resora/destinationfinalizer.h"
#include "resora/exportinternal.h"
#include "resora/importinternal.h"
#include "resora/resoraimport.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <thread>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

using namespace resora;

namespace {

constexpr qint64 kMiB = 1 << 20;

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
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<unreadable>");
}

QStringList entries(const QString &dir)
{
    QStringList e = QDir(dir).entryList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System);
    e.sort();
    return e;
}

// name -> content of every entry except `skip`
QMap<QString, QByteArray> snapshot(const QString &dir, const QString &skip = {})
{
    QMap<QString, QByteArray> m;
    for (const QString &n : entries(dir))
        if (n != skip)
            m.insert(n, slurp(dir + QLatin1Char('/') + n));
    return m;
}

BundledExportInput bundledInput(const QStringList &sources, qint64 thumbBytes = 0)
{
    BundledExportInput in;
    in.appVersion = QStringLiteral("test");
    in.analytics = QJsonObject{{"total", int(sources.size())}};
    for (const QString &s : sources) {
        ExportImage e;
        e.sourcePath = s;
        e.metadata = QJsonObject{{"format", "PNG"}, {"width", 1}, {"height", 1}};
        e.thumbnail = thumbBytes > 0 ? pattern(thumbBytes, 99) : QByteArray("TH");
        in.images.append(e);
    }
    return in;
}

LinkedExportInput linkedInput(const QStringList &sources, qint64 thumbBytes = 0)
{
    LinkedExportInput in;
    in.appVersion = QStringLiteral("test");
    in.analytics = QJsonObject{{"total", int(sources.size())}};
    for (const QString &s : sources) {
        LinkedImage e;
        e.sourcePath = s;
        e.metadata = QJsonObject{{"format", "PNG"}, {"width", 1}, {"height", 1}};
        e.thumbnail = thumbBytes > 0 ? pattern(thumbBytes, 99) : QByteArray("TH");
        in.images.append(e);
    }
    return in;
}

struct Outcome
{
    ExportError error = ExportError::None;
    QString message;
    QList<ImageIssue> issues;
    bool ok() const { return error == ExportError::None; }
};

Outcome runExport(bool linked, const QStringList &sources, const QString &target, const ExportProgressFn &progress = {},
                  const detail::ExportSeams &seams = {}, qint64 thumbBytes = 0)
{
    if (linked) {
        const auto r = detail::exportLinkedWith(linkedInput(sources, thumbBytes), target, progress, seams);
        return {r.error, r.message, r.issues};
    }
    const auto r = detail::exportBundledWith(bundledInput(sources, thumbBytes), target, progress, seams);
    return {r.error, r.message, r.issues};
}

// ------------------------------------------------------------------------------------------------
// Child process side
// ------------------------------------------------------------------------------------------------

// Tells the parent we are at the kill point, then waits to be killed (bounded: never outlives a
// crashed parent by more than a minute).
[[noreturn]] void park()
{
    std::fputs("PARKED\n", stdout);
    std::fflush(stdout);
    QThread::sleep(60);
    ::_exit(3);
}

// --helper export <bundled|linked> <writing|written|verifying|swapped|moved> <source> <target>
int helperExport(const QStringList &a)
{
    const bool linked = a[0] == QLatin1String("linked");
    const QString stage = a[1], source = a[2], target = a[3];
    detail::ExportSeams seams;
    ExportProgressFn progress = [&](const ExportProgress &p) {
        if (stage == QLatin1String("writing") && p.stage == ExportProgress::Writing && p.done >= quint64(2 * kMiB))
            park();
        if (stage == QLatin1String("verifying") && p.stage == ExportProgress::Verifying)
            park();
        return true;
    };
    if (stage == QLatin1String("written"))
        seams.afterWrite = [](const QString &) { park(); };
#ifdef Q_OS_WIN
    // "swapped": killed after ReplaceFileW succeeded, before the backup of the old file is removed.
    // "moved": the on-disk shape of a ReplaceFileW stopped half way (old file renamed away, new one
    // not yet in place). Simulated with a rename: a kill cannot be aimed inside the real call.
    if (stage == QLatin1String("swapped") || stage == QLatin1String("moved")) {
        seams.finalize = [&](const QString &tmp, const QString &dst) {
            const auto w = [](const QString &s) { return QDir::toNativeSeparators(s).toStdWString(); };
            detail::FinalizeOps ops;
            ops.moveNew = [](const QString &, const QString &) -> unsigned long { return 183ul; };
            ops.restore = ops.moveNew;
            ops.replace = [&](const QString &d, const QString &src, const QString &bak) -> unsigned long {
                if (stage == QLatin1String("moved")) {
                    if (MoveFileExW(w(d).c_str(), w(bak).c_str(), 0))
                        park();
                } else if (ReplaceFileW(w(d).c_str(), w(src).c_str(), w(bak).c_str(), REPLACEFILE_IGNORE_MERGE_ERRORS,
                                        nullptr, nullptr)) {
                    park();
                }
                return GetLastError();
            };
            return detail::finalizeWith(ops, tmp, dst);
        };
    }
#endif
    runExport(linked, {source}, target, progress, seams, linked ? 4 * kMiB : 0);
    return 2;  // the kill point was never reached
}

// --helper open <marker|midimage|secondimage|opened> <container> <cacheRoot>
int helperOpen(const QStringList &a)
{
    const QString stage = a[0];
    OpenOptions o;
    o.cacheRoot = a[2];
    const OpenResult r = openResora(a[1], o, [&](const ImportProgress &p) {
        if (p.stage != ImportProgress::Extracting)
            return true;
        if (stage == QLatin1String("marker") && p.done == 0)
            park();
        if (stage == QLatin1String("midimage") && p.done > 0)
            park();
        if (stage == QLatin1String("secondimage")) {  // first image final, second one in progress
            const QDir root(a[2]);
            for (const QString &d : root.entryList({"doc-*"}, QDir::Dirs)) {
                const QDir doc(root.filePath(d));
                if (!doc.entryList({"*.png"}, QDir::Files).isEmpty() && !doc.entryList({"*.part"}, QDir::Files).isEmpty())
                    park();
            }
        }
        return true;
    });
    if (stage == QLatin1String("opened") && r.ok())
        park();
    return 2;
}

// ------------------------------------------------------------------------------------------------
// Parent side
// ------------------------------------------------------------------------------------------------

// Starts the child and returns once it is parked; nullptr (with `why`) otherwise.
std::unique_ptr<QProcess> startParked(const QStringList &args, QString *why)
{
    auto pr = std::make_unique<QProcess>();
    pr->start(QCoreApplication::applicationFilePath(), QStringList{"--helper"} + args);
    QByteArray out;
    QElapsedTimer t;
    t.start();
    while (!out.contains("PARKED") && t.elapsed() < 30000) {
        pr->waitForReadyRead(100);
        out += pr->readAllStandardOutput();
        if (pr->state() == QProcess::NotRunning)
            break;
    }
    if (out.contains("PARKED"))
        return pr;
    *why = QStringLiteral("child never parked (exit %1): %2").arg(pr->exitCode()).arg(QString::fromLocal8Bit(pr->readAllStandardError()));
    pr->kill();
    pr->waitForFinished(10000);
    return nullptr;
}

bool killNow(QProcess &pr)
{
    pr.kill();  // TerminateProcess: no destructors, no cleanup code runs
    return pr.waitForFinished(10000);
}

#ifdef Q_OS_WIN
// A foreign handle on a file, as a scanner or indexer would hold it. share = what others may still do.
class Lock
{
public:
    Lock() = default;
    Lock(const QString &p, DWORD share) { acquire(p, share); }
    ~Lock() { release(); }
    bool acquire(const QString &p, DWORD share)
    {
        h_ = CreateFileW(QDir::toNativeSeparators(p).toStdWString().c_str(), GENERIC_READ, share, nullptr, OPEN_EXISTING,
                         FILE_ATTRIBUTE_NORMAL, nullptr);
        return held();
    }
    bool held() const { return h_ != INVALID_HANDLE_VALUE; }
    void release()
    {
        if (held())
            CloseHandle(h_);
        h_ = INVALID_HANDLE_VALUE;
    }

private:
    HANDLE h_ = INVALID_HANDLE_VALUE;
};

constexpr DWORD kShareNone = 0;
constexpr DWORD kShareRead = FILE_SHARE_READ;
constexpr DWORD kShareNoDelete = FILE_SHARE_READ | FILE_SHARE_WRITE;

void shareRows()
{
    QTest::addColumn<bool>("linked");
    QTest::addColumn<uint>("share");
    for (bool linked : {false, true}) {
        const QByteArray m = linked ? "linked" : "bundled";
        QTest::newRow(m + " none") << linked << uint(kShareNone);
        QTest::newRow(m + " read-only-share") << linked << uint(kShareRead);
        QTest::newRow(m + " no-delete-share") << linked << uint(kShareNoDelete);
    }
}
#endif

void modeRows()
{
    QTest::addColumn<bool>("linked");
    QTest::newRow("bundled") << false;
    QTest::newRow("linked") << true;
}

}  // namespace

class TstInterrupt : public QObject
{
    Q_OBJECT
    std::unique_ptr<QTemporaryDir> dir_;  // fresh per test: exact folder listings stay meaningful
    QString p(const QString &n) const { return dir_->filePath(n); }
    QString target() const { return p(QStringLiteral("out/keep.resora")); }
    QString outDir() const { return p(QStringLiteral("out")); }

    // A real previous export at the destination; returns its bytes.
    QByteArray makePrevious(bool linked)
    {
        QDir().mkpath(outDir());
        put(p("src/old.png"), pattern(3000, 1));
        const Outcome r = runExport(linked, {p("src/old.png")}, target());
        return r.ok() ? slurp(target()) : QByteArray();
    }
    bool opens(const QString &file, QString *why = nullptr)
    {
        OpenOptions o;
        o.cacheRoot = p(QStringLiteral("verify-cache"));
        OpenResult r = openResora(file, o);
        if (why)
            *why = r.message;
        return r.ok() && closeDocument(&r.document);
    }
    QString tempIn(const QString &dir) const
    {
        const QStringList t = QDir(dir).entryList({"*.tmp"}, QDir::Files);
        return t.size() == 1 ? dir + QLatin1Char('/') + t.first() : QString();
    }

private slots:
    void init()
    {
        dir_ = std::make_unique<QTemporaryDir>();
        QVERIFY(dir_->isValid());
    }
    void cleanup() { dir_.reset(); }

#ifdef Q_OS_WIN
    // ---------------- Locked files (antivirus / indexer simulation) ----------------

    void lockedDestination_data() { shareRows(); }
    void lockedDestination()
    {
        QFETCH(bool, linked);
        QFETCH(uint, share);
        const QByteArray previous = makePrevious(linked);
        QVERIFY(!previous.isEmpty());
        QVERIFY(put(p("src/new.png"), pattern(5000, 2)));
        Lock lock(target(), share);
        QVERIFY(lock.held());
        const Outcome r = runExport(linked, {p("src/new.png")}, target());
        lock.release();
        QCOMPARE(r.error, ExportError::FinalizeFailed);
        QVERIFY2(r.message.contains("previous file was kept"), qPrintable(r.message));
        QCOMPARE(slurp(target()), previous);
        QCOMPARE(entries(outDir()), QStringList{"keep.resora"});  // no temp, no backup
        const Outcome again = runExport(linked, {p("src/new.png")}, target());
        QVERIFY2(again.ok(), qPrintable(again.message));
        QCOMPARE(entries(outDir()), QStringList{"keep.resora"});
    }

    // The holder lets go while the finalizer is inside its retry window (~750 ms in total).
    void destinationReleasedDuringFinalize_data() { shareRows(); }
    void destinationReleasedDuringFinalize()
    {
        QFETCH(bool, linked);
        QFETCH(uint, share);
        const QByteArray previous = makePrevious(linked);
        QVERIFY(!previous.isEmpty());
        QVERIFY(put(p("src/new.png"), pattern(5000, 2)));
        Lock lock(target(), share);
        QVERIFY(lock.held());
        std::thread releaser;
        const Outcome r = runExport(linked, {p("src/new.png")}, target(), [&](const ExportProgress &pr) {
            if (pr.stage == ExportProgress::Finalizing && !releaser.joinable())
                releaser = std::thread([&] {
                    QThread::msleep(120);
                    lock.release();
                });
            return true;
        });
        QVERIFY(releaser.joinable());
        releaser.join();
        QVERIFY2(r.ok(), qPrintable(r.message));
        QVERIFY(slurp(target()) != previous);
        QVERIFY(opens(target()));
        QCOMPARE(entries(outDir()), QStringList{"keep.resora"});
    }

    // A scanner grabs the freshly written temporary file just before the swap and keeps it.
    void lockedTempKeepsPrevious_data() { shareRows(); }
    void lockedTempKeepsPrevious()
    {
        QFETCH(bool, linked);
        QFETCH(uint, share);
        const QByteArray previous = makePrevious(linked);
        QVERIFY(!previous.isEmpty());
        QVERIFY(put(p("src/new.png"), pattern(5000, 2)));
        Lock lock;
        QString temp;
        const Outcome r = runExport(linked, {p("src/new.png")}, target(), [&](const ExportProgress &pr) {
            if (pr.stage == ExportProgress::Finalizing) {
                temp = tempIn(outDir());
                lock.acquire(temp, share);
            }
            return true;
        });
        QVERIFY(!temp.isEmpty());
        QVERIFY(lock.held());
        lock.release();
        QCOMPARE(r.error, ExportError::FinalizeFailed);
        QVERIFY(!r.message.isEmpty());
        qInfo("message: %s", qPrintable(r.message));
        QCOMPARE(slurp(target()), previous);
        // The temporary file cannot be deleted while it is held: it stays behind.
        QCOMPARE(entries(outDir()), (QStringList{"keep.resora", QFileInfo(temp).fileName()}));
        QVERIFY2(r.message.contains(QFileInfo(temp).fileName()), qPrintable(r.message));
    }

    // Same, but the scanner is quick: it lets go after 120 ms, well inside the retry window.
    void tempReleasedDuringFinalize_data() { shareRows(); }
    void tempReleasedDuringFinalize()
    {
        QFETCH(bool, linked);
        QFETCH(uint, share);
        QVERIFY(!makePrevious(linked).isEmpty());
        QVERIFY(put(p("src/new.png"), pattern(5000, 2)));
        Lock lock;
        std::thread releaser;
        const Outcome r = runExport(linked, {p("src/new.png")}, target(), [&](const ExportProgress &pr) {
            if (pr.stage == ExportProgress::Finalizing && !releaser.joinable() && lock.acquire(tempIn(outDir()), share))
                releaser = std::thread([&] {
                    QThread::msleep(120);
                    lock.release();
                });
            return true;
        });
        QVERIFY(releaser.joinable());
        releaser.join();
        QVERIFY2(r.ok(), qPrintable(r.message));
        QVERIFY(opens(target()));
        QCOMPARE(entries(outDir()), QStringList{"keep.resora"});
    }

    // ---------------- Locked container / locked source images ----------------

    void openLockedContainer_data() { modeRows(); }
    void openLockedContainer()
    {
        QFETCH(bool, linked);
        const QByteArray bytes = makePrevious(linked);
        QVERIFY(!bytes.isEmpty());
        OpenOptions o;
        o.cacheRoot = p("cache");
        {
            Lock lock(target(), kShareNone);
            QVERIFY(lock.held());
            const OpenResult r = openResora(target(), o);
            QCOMPARE(r.error, OpenError::Container);
            QCOMPARE(r.containerError, Error::IoError);
            QVERIFY2(r.message.contains("Cannot open"), qPrintable(r.message));
            QVERIFY(r.document.images.isEmpty() && r.document.cacheDir.isEmpty());
            QCOMPARE(entries(p("cache")), QStringList());  // nothing extracted
        }
        {
            Lock lock(target(), kShareRead);  // a holder that allows reading does not block opening
            QVERIFY(lock.held());
            OpenResult r = openResora(target(), o);
            QVERIFY2(r.ok(), qPrintable(r.message));
            QVERIFY(closeDocument(&r.document));
        }
        QCOMPARE(slurp(target()), bytes);
        QCOMPARE(entries(p("cache")), QStringList());
    }

    void lockedSourceAtExport_data() { modeRows(); }
    void lockedSourceAtExport()
    {
        QFETCH(bool, linked);
        const QByteArray previous = makePrevious(linked);
        QVERIFY(!previous.isEmpty());
        QVERIFY(put(p("src/new.png"), pattern(5000, 2)));
        Lock lock(p("src/new.png"), kShareNone);
        QVERIFY(lock.held());
        const Outcome r = runExport(linked, {p("src/new.png")}, target());
        QCOMPARE(r.error, ExportError::SourceProblem);
        QCOMPARE(r.issues.size(), 1);
        QCOMPARE(r.issues.first().kind, SourceIssue::Unreadable);
        QCOMPARE(slurp(target()), previous);
        QCOMPARE(entries(outDir()), QStringList{"keep.resora"});
    }

    // The source becomes locked after it was validated, while the container is being written.
    void sourceLockedDuringWriting_data() { modeRows(); }
    void sourceLockedDuringWriting()
    {
        QFETCH(bool, linked);
        const QByteArray previous = makePrevious(linked);
        QVERIFY(!previous.isEmpty());
        QVERIFY(put(p("src/new.png"), pattern(3 * kMiB, 2)));
        Lock lock;
        const Outcome r = runExport(linked, {p("src/new.png")}, target(), [&](const ExportProgress &pr) {
            // Bundled reports Writing before it opens the next source (the first entry is the thumbnail).
            if (pr.stage == ExportProgress::Writing && !lock.held())
                lock.acquire(p("src/new.png"), kShareNone);
            return true;
        });
        QVERIFY(lock.held());
        lock.release();
        QCOMPARE(r.error, linked ? ExportError::SourceProblem : ExportError::WriteFailed);
        QVERIFY2(!r.message.isEmpty(), "no error message");
        qInfo("message: %s", qPrintable(r.message));
        QCOMPARE(slurp(target()), previous);
        QCOMPARE(entries(outDir()), QStringList{"keep.resora"});
    }

    void lockedLinkedSourceAtOpen()
    {
        QDir().mkpath(outDir());
        QVERIFY(put(p("src/a.png"), pattern(5000, 3)));
        QVERIFY(put(p("src/b.png"), pattern(6000, 4)));
        QVERIFY(runExport(true, {p("src/a.png"), p("src/b.png")}, target()).ok());
        const QByteArray bytes = slurp(target());
        {
            Lock lock(p("src/b.png"), kShareNone);
            QVERIFY(lock.held());
            const OpenResult r = openResora(target());
            QCOMPARE(r.error, OpenError::LinksBlocked);
            QCOMPARE(r.problems.size(), 1);
            QCOMPARE(r.problems.first().state, LinkState::Unreadable);
            QVERIFY2(r.problems.first().message.contains("Cannot read"), qPrintable(r.problems.first().message));
            QVERIFY(r.document.images.isEmpty());
        }
        const OpenResult r = openResora(target());
        QVERIFY2(r.ok(), qPrintable(r.message));
        QCOMPARE(slurp(target()), bytes);
    }

    // A scanner still holds an extracted copy when the document is closed, or when the sweep runs.
    void lockedCacheFileIsRetried()
    {
        QVERIFY(!makePrevious(false).isEmpty());
        OpenOptions o;
        o.cacheRoot = p("cache");
        OpenResult r = openResora(target(), o);
        QVERIFY2(r.ok(), qPrintable(r.message));
        const QString cacheDir = r.document.cacheDir, image = r.document.images.first().path;
        Lock lock(image, kShareRead);
        QVERIFY(lock.held());
        QVERIFY(!closeDocument(&r.document));
        QCOMPARE(r.document.cacheDir, cacheDir);
        QVERIFY(QFileInfo::exists(image));
        QVERIFY(QFileInfo::exists(cacheDir + "/.resora-cache"));  // still provably ours
        lock.release();
        QVERIFY(closeDocument(&r.document));
        QCOMPARE(entries(p("cache")), QStringList());
    }
#endif

    // ---------------- Interrupted export (child killed; NOT a power loss) ----------------

    void killedExport_data()
    {
        QTest::addColumn<bool>("linked");
        QTest::addColumn<QString>("stage");
        for (bool linked : {false, true}) {
            const QByteArray m = linked ? "linked" : "bundled";
            QStringList stages{"writing", "written", "verifying"};
#ifdef Q_OS_WIN
            stages << "swapped" << "moved";
#endif
            for (const QString &s : stages)
                QTest::newRow(m + " " + s.toLatin1()) << linked << s;
        }
    }
    void killedExport()
    {
        QFETCH(bool, linked);
        QFETCH(QString, stage);
        const QByteArray previous = makePrevious(linked);
        QVERIFY(!previous.isEmpty());
        QVERIFY(put(p("src/new.png"), pattern(4 * kMiB, 2)));

        QString why;
        auto child = startParked({"export", linked ? "linked" : "bundled", stage, p("src/new.png"), target()}, &why);
        QVERIFY2(child, qPrintable(why));
        QVERIFY(killNow(*child));

        const QMap<QString, QByteArray> left = snapshot(outDir(), "keep.resora");
        QStringList sizes;
        for (auto it = left.cbegin(); it != left.cend(); ++it)
            sizes << QStringLiteral("%1 (%2 bytes)").arg(it.key()).arg(it.value().size());
        qInfo("destination %s; leftovers: %s", QFileInfo::exists(target()) ? "present" : "ABSENT",
              qPrintable(sizes.join(", ")));
        for (const QString &n : left.keys())
            QVERIFY2(n.startsWith("keep.resora.") && n.contains(".tmp"), qPrintable(n));

        if (stage == "moved") {  // simulated half-done replace: nothing at the destination
            QVERIFY(!QFileInfo::exists(target()));
            QCOMPARE(left.size(), 2);
            QCOMPARE(left.values().count(previous), 1);  // old file survives only under the backup name
        } else if (stage == "swapped") {  // new file in place, old one still under the backup name
            QVERIFY(slurp(target()) != previous);
            QVERIFY2(opens(target(), &why), qPrintable(why));
            QCOMPARE(left.size(), 1);
            QCOMPARE(left.first(), previous);
        } else {
            QCOMPARE(slurp(target()), previous);
            QVERIFY2(opens(target(), &why), qPrintable(why));
            QCOMPARE(left.size(), 1);
        }

        // Leftovers do not block the next export, and nothing removes or alters them.
        const Outcome again = runExport(linked, {p("src/new.png")}, target());
        QVERIFY2(again.ok(), qPrintable(again.message));
        QVERIFY2(opens(target(), &why), qPrintable(why));
        sweepStaleCache(p("verify-cache"));
        QCOMPARE(snapshot(outDir(), "keep.resora"), left);
    }

    // ---------------- Killed open: extraction cache ----------------

#ifdef Q_OS_WIN
    static bool backdate(const QString &path, qint64 seconds)
    {
        const HANDLE h = CreateFileW(QDir::toNativeSeparators(path).toStdWString().c_str(), FILE_WRITE_ATTRIBUTES,
                                     FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS,
                                     nullptr);
        if (h == INVALID_HANDLE_VALUE)
            return false;
        FILETIME ft;
        GetSystemTimeAsFileTime(&ft);
        ULARGE_INTEGER t;
        t.LowPart = ft.dwLowDateTime;
        t.HighPart = ft.dwHighDateTime;
        t.QuadPart -= quint64(seconds) * 10000000ull;
        ft.dwLowDateTime = t.LowPart;
        ft.dwHighDateTime = t.HighPart;
        const bool ok = SetFileTime(h, nullptr, nullptr, &ft);
        CloseHandle(h);
        return ok;
    }

    void killedOpenCacheIsSwept_data()
    {
        QTest::addColumn<QString>("stage");
        QTest::addColumn<int>("finals");
        QTest::addColumn<int>("parts");
        QTest::newRow("marker only") << "marker" << 0 << 0;
        QTest::newRow("mid image") << "midimage" << 0 << 1;
        QTest::newRow("second image") << "secondimage" << 1 << 1;
        QTest::newRow("opened, never closed") << "opened" << 2 << 0;
    }
    void killedOpenCacheIsSwept()
    {
        QFETCH(QString, stage);
        QFETCH(int, finals);
        QFETCH(int, parts);
        QDir().mkpath(outDir());
        QVERIFY(put(p("src/a.png"), pattern(3 * kMiB, 5)));
        QVERIFY(put(p("src/b.png"), pattern(3 * kMiB, 6)));
        QVERIFY(runExport(false, {p("src/a.png"), p("src/b.png")}, target()).ok());
        const QByteArray bytes = slurp(target());
        const QString root = p("cache");

        QString why;
        auto child = startParked({"open", stage, target(), root}, &why);
        QVERIFY2(child, qPrintable(why));
        SweepOptions eager;
        eager.minAgeSeconds = 0;
        eager.unknownOwnerMinAgeSeconds = 0;
        const SweepReport live = sweepStaleCache(root, eager);  // owner is a live process
        QCOMPARE(live.skippedActive, 1);
        QCOMPARE(live.removed, 0);
        QVERIFY(killNow(*child));

        QCOMPARE(entries(root).size(), 1);
        const QString doc = root + QLatin1Char('/') + entries(root).first();
        QVERIFY(QFileInfo::exists(doc + "/.resora-cache"));
        QCOMPARE(QDir(doc).entryList({"*.png"}, QDir::Files).size(), finals);
        QCOMPARE(QDir(doc).entryList({"*.part"}, QDir::Files).size(), parts);

        const SweepReport young = sweepStaleCache(root);  // default: at least 1 h old
        QCOMPARE(young.skippedRecent, 1);
        QCOMPARE(young.removed, 0);
        for (const QString &n : entries(doc))
            QVERIFY(backdate(doc + QLatin1Char('/') + n, 7200));
        QVERIFY(backdate(doc, 7200));
        const SweepReport old = sweepStaleCache(root);
        QCOMPARE(old.removed, 1);
        QCOMPARE(entries(root), QStringList());
        QCOMPARE(slurp(target()), bytes);
    }
#endif

    // A kill between creating the folder and finishing the marker cannot be aimed from a test, so these
    // shapes are built by hand. Without a valid marker the sweep's documented rule is "keep".
    void sweepKeepsFolderWithUnfinishedMarker_data()
    {
        QTest::addColumn<bool>("hasMarker");
        QTest::addColumn<QByteArray>("marker");
        QTest::newRow("empty folder, no marker") << false << QByteArray();
        QTest::newRow("empty marker") << true << QByteArray();
        QTest::newRow("truncated marker") << true << QByteArray("{\"app\":\"RESORA\",\"kind\":\"resora-docu");
    }
    void sweepKeepsFolderWithUnfinishedMarker()
    {
        QFETCH(bool, hasMarker);
        QFETCH(QByteArray, marker);
        const QString doc = p("cache/doc-0123456789abcdef0123456789abcdef");
        QVERIFY(QDir().mkpath(doc));
        if (hasMarker)
            QVERIFY(put(doc + "/.resora-cache", marker));
        SweepOptions eager;
        eager.minAgeSeconds = 0;
        eager.unknownOwnerMinAgeSeconds = 0;
        const SweepReport r = sweepStaleCache(p("cache"), eager);
        QCOMPARE(r.removed, 0);
        QCOMPARE(r.skippedUnsafe, 1);
        QVERIFY(QFileInfo(doc).isDir());
    }
};

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const QStringList args = app.arguments();
    if (args.size() > 2 && args[1] == QLatin1String("--helper")) {
        const QStringList rest = args.mid(3);
        if (args[2] == QLatin1String("export") && rest.size() == 4)
            return helperExport(rest);
        if (args[2] == QLatin1String("open") && rest.size() == 3)
            return helperOpen(rest);
        return 64;
    }
    TstInterrupt test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_resorainterrupt.moc"
