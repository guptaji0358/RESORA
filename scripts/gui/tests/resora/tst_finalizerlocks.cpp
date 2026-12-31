// Destination finalizer: real file locks held by another handle (Phase 7 crash-safety / lock audit).
// Windows only: each test holds the temp or destination file open with CreateFileW, deliberately
// WITHOUT FILE_SHARE_DELETE (and sometimes without FILE_SHARE_WRITE), then checks that finalizeDestination:
//   * never deletes the temporary file itself (the caller owns cleanup, and only after keepTemp is false),
//   * leaves the previous destination readable and unchanged when it fails,
//   * leaves no stray backup file behind on a clean failure.
// Links resora_format + QtTest only (no widgets). Not a power-cut test: see implement.md (manual procedure).
#include "resora/destinationfinalizer.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>

#include <thread>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace resora;

namespace {

bool put(const QString &p, const QByteArray &d)
{
    QFile f(p);
    return f.open(QIODevice::WriteOnly) && f.write(d) == d.size();
}

QByteArray slurp(const QString &p)
{
    QFile f(p);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

#ifdef Q_OS_WIN
// RAII handle that keeps a file open with the given access and sharing flags (no FILE_SHARE_DELETE
// unless a test asks for it). Models another program holding the file.
class Hold
{
public:
    bool open(const QString &path, DWORD access, DWORD share)
    {
        const std::wstring w = QDir::toNativeSeparators(path).toStdWString();
        h_ = CreateFileW(w.c_str(), access, share, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        return h_ != INVALID_HANDLE_VALUE;
    }
    void close()
    {
        if (h_ != INVALID_HANDLE_VALUE)
            CloseHandle(h_);
        h_ = INVALID_HANDLE_VALUE;
    }
    ~Hold() { close(); }

private:
    HANDLE h_ = INVALID_HANDLE_VALUE;
};

constexpr DWORD kReadShareOnly = FILE_SHARE_READ;                  // no WRITE, no DELETE
constexpr DWORD kReadWriteShare = FILE_SHARE_READ | FILE_SHARE_WRITE;  // no DELETE
#endif

}  // namespace

class TstFinalizerLocks : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir_;
    QString p(const QString &name) const { return dir_.filePath(name); }
    // Stray backup files of `target` ("<target>.<8 hex>.tmp"), excluding `tmp` itself.
    QStringList backupsOf(const QString &target) const
    {
        return QDir(dir_.path()).entryList({QFileInfo(target).fileName() + QStringLiteral(".*.tmp")}, QDir::Files);
    }

private slots:
    void initTestCase() { QVERIFY(dir_.isValid()); }

    // Destination held open by another program (read share only): the swap must fail cleanly.
    void lockedDestinationKeepsTempAndPrevious()
    {
#ifndef Q_OS_WIN
        QSKIP("Windows file-lock semantics");
#else
        QVERIFY(put(p("dl.tmp"), "new-content"));
        QVERIFY(put(p("dl.resora"), "previous"));
        Hold held;
        QVERIFY(held.open(p("dl.resora"), GENERIC_READ, kReadShareOnly));
        const auto r = finalizeDestination(p("dl.tmp"), p("dl.resora"));
        QVERIFY(!r.ok());
        QCOMPARE(r.status, FinalizeStatus::DestinationLocked);
        QVERIFY(!r.message.isEmpty());
        QVERIFY(r.osError != 0);
        QVERIFY(!r.keepTemp);                              // clean failure: state verified, caller may delete tmp
        QVERIFY(QFile::exists(p("dl.tmp")));               // the finalizer itself never deletes the temp
        QCOMPARE(slurp(p("dl.tmp")), QByteArray("new-content"));
        QCOMPARE(slurp(p("dl.resora")), QByteArray("previous"));
        QCOMPARE(backupsOf(p("dl.resora")), QStringList());  // no stray backup
        held.close();
        // Once released, the same temp finalizes normally: nothing was lost by the failed attempt.
        QVERIFY2(finalizeDestination(p("dl.tmp"), p("dl.resora")).ok(), "retry after release must succeed");
        QCOMPARE(slurp(p("dl.resora")), QByteArray("new-content"));
#endif
    }

    // Temp file held without FILE_SHARE_WRITE: the flush step cannot open it, so nothing moves at all.
    void tempLockedAgainstFlushKeepsTargetAbsent()
    {
#ifndef Q_OS_WIN
        QSKIP("Windows file-lock semantics");
#else
        QVERIFY(put(p("tf.tmp"), "new"));
        Hold held;
        QVERIFY(held.open(p("tf.tmp"), GENERIC_READ, kReadShareOnly));
        const auto r = finalizeDestination(p("tf.tmp"), p("tf.resora"));
        QVERIFY(!r.ok());
        QCOMPARE(r.status, FinalizeStatus::Failed);        // flush open refused; no retry loop for this path
        QCOMPARE(r.osError, 32ul);                          // ERROR_SHARING_VIOLATION
        QVERIFY(!r.keepTemp);
        QVERIFY(!QFile::exists(p("tf.resora")));           // destination was never created
        QVERIFY(QFile::exists(p("tf.tmp")));
        QCOMPARE(slurp(p("tf.tmp")), QByteArray("new"));
        held.close();
#endif
    }

    // Temp file flushable but held without FILE_SHARE_DELETE: the move into a NEW destination is refused
    // on every attempt. The retry loop must give up cleanly and keep the temp file.
    void tempLockedAgainstMoveNewKeepsTemp()
    {
#ifndef Q_OS_WIN
        QSKIP("Windows file-lock semantics");
#else
        QVERIFY(put(p("tm.tmp"), "new"));
        Hold held;
        QVERIFY(held.open(p("tm.tmp"), GENERIC_READ | GENERIC_WRITE, kReadWriteShare));
        const auto r = finalizeDestination(p("tm.tmp"), p("tm.resora"));
        QVERIFY(!r.ok());
        QCOMPARE(r.status, FinalizeStatus::DestinationLocked);  // sharing violation => transient, retries exhausted
        QVERIFY(!r.keepTemp);
        QVERIFY(!QFile::exists(p("tm.resora")));
        QVERIFY(QFile::exists(p("tm.tmp")));
        QCOMPARE(slurp(p("tm.tmp")), QByteArray("new"));
        held.close();
#endif
    }

    // Temp file held without FILE_SHARE_DELETE while a previous destination exists: ReplaceFileW must not
    // lose the previous content. Either the old file stays under its name, or (uncertain case) it is kept
    // under the reported backup name with keepTemp set so nothing is deleted.
    void tempLockedAgainstReplaceKeepsPreviousContent()
    {
#ifndef Q_OS_WIN
        QSKIP("Windows file-lock semantics");
#else
        QVERIFY(put(p("tr.tmp"), "new-content"));
        QVERIFY(put(p("tr.resora"), "previous"));
        Hold held;
        QVERIFY(held.open(p("tr.tmp"), GENERIC_READ | GENERIC_WRITE, kReadWriteShare));
        const auto r = finalizeDestination(p("tr.tmp"), p("tr.resora"));
        QVERIFY(!r.ok());
        QVERIFY(QFile::exists(p("tr.tmp")) || r.keepTemp);   // temp survives unless it was reported as moved
        const QStringList backups = backupsOf(p("tr.resora"));
        if (QFile::exists(p("tr.resora"))) {
            QCOMPARE(slurp(p("tr.resora")), QByteArray("previous"));
            QVERIFY(backups.isEmpty());                       // clean: no backup left behind
            QVERIFY(!r.keepTemp);
        } else {
            // Old content must still exist under a reported backup name; nothing may be silently lost.
            QCOMPARE(r.status, FinalizeStatus::NeedsAttention);
            QVERIFY(r.keepTemp);
            QCOMPARE(backups.size(), 1);
            QCOMPARE(slurp(p(backups.first())), QByteArray("previous"));
        }
        held.close();
#endif
    }

    // A temp lock released during the retry window: the finalizer must succeed, not give up early.
    void transientTempLockReleasedDuringRetry()
    {
#ifndef Q_OS_WIN
        QSKIP("Windows file-lock semantics");
#else
        QVERIFY(put(p("tt.tmp"), "new"));
        Hold held;
        QVERIFY(held.open(p("tt.tmp"), GENERIC_READ | GENERIC_WRITE, kReadWriteShare));
        std::thread releaser([&held] {
            QThread::msleep(120);
            held.close();
        });
        const auto r = finalizeDestination(p("tt.tmp"), p("tt.resora"));
        releaser.join();
        QVERIFY2(r.ok(), qPrintable(r.message));
        QVERIFY(!QFile::exists(p("tt.tmp")));
        QCOMPARE(slurp(p("tt.resora")), QByteArray("new"));
#endif
    }
};

QTEST_APPLESS_MAIN(TstFinalizerLocks)
#include "tst_finalizerlocks.moc"
