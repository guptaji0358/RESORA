// Single-instance forwarding: wire codec + a real QLocalServer/QLocalSocket round trip on a unique name.
// The client runs on its own thread because forwardOpenRequest() blocks; the server needs this thread's loop.
#include <QCoreApplication>
#include <QDateTime>
#include <QElapsedTimer>
#include <QFile>
#include <QLocalServer>
#include <QLocalSocket>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>
#include <memory>
#include <utility>

#include "singleinstance/instanceclient.h"
#include "singleinstance/instanceserver.h"
#include "singleinstance/openrequest.h"

using namespace singleinstance;

namespace {
// Runs a client call on a QThread (not std::thread) so Qt's QThreadPrivate::finish() tears down
// per-thread QThreadStorage/locale state before the OS thread exits, and always waits on scope exit.
struct ScopedClientThread {
    std::unique_ptr<QThread> thread;

    template <typename Fn>
    explicit ScopedClientThread(Fn &&fn)
        : thread(QThread::create(std::forward<Fn>(fn)))
    {
        thread->start();
    }

    void wait() { thread->wait(); }

    ~ScopedClientThread()
    {
        if (thread)
            thread->wait();
    }
};
}  // namespace

class TstSingleInstance : public QObject
{
    Q_OBJECT

private:
    static QString uniqueName()
    {
        return QStringLiteral("resora-test-%1-%2")
            .arg(QCoreApplication::applicationPid())
            .arg(QDateTime::currentMSecsSinceEpoch());
    }

private slots:
    void encodeDecodeRoundTrip()
    {
        const QString path = QStringLiteral("C:/Dashboards/My Session.RESORA");
        const QByteArray line = encodeOpenRequest(path);
        QVERIFY(line.endsWith('\n'));
        QCOMPARE(decodeOpenRequest(line), path);
        QCOMPARE(decodeOpenRequest(line.chopped(1)), path);  // newline optional
    }

    void decodeRejectsBadRequests()
    {
        QCOMPARE(decodeOpenRequest(""), QString());
        QCOMPARE(decodeOpenRequest("not json\n"), QString());
        QCOMPARE(decodeOpenRequest("[1,2]\n"), QString());
        QCOMPARE(decodeOpenRequest(R"({"protocol":"other","version":1,"path":"C:/a.resora"})"), QString());
        QCOMPARE(decodeOpenRequest(R"({"protocol":"resora-open","version":2,"path":"C:/a.resora"})"), QString());
        QCOMPARE(decodeOpenRequest(R"({"protocol":"resora-open","path":"C:/a.resora"})"), QString());
        QCOMPARE(decodeOpenRequest(R"({"protocol":"resora-open","version":1,"path":"a.resora"})"), QString());  // relative
        QCOMPARE(decodeOpenRequest(R"({"protocol":"resora-open","version":1,"path":"C:/a.png"})"), QString());
        QCOMPARE(decodeOpenRequest(R"({"protocol":"resora-open","version":1,"path":""})"), QString());
        const QByteArray huge = QByteArray(kMaxRequestBytes + 1, 'x');
        QCOMPARE(decodeOpenRequest(huge), QString());
    }

    void noRunningInstanceIsReported()
    {
        QCOMPARE(forwardOpenRequest(uniqueName(), QStringLiteral("C:/a.resora"), 300), ForwardResult::NoRunningInstance);
    }

    void secondServerCannotTakeOwnedName()
    {
        const QString name = uniqueName();
        InstanceServer first;
        QVERIFY(first.listen(name));
        InstanceServer second;
        QVERIFY(!second.listen(name));
    }

    void forwardsPathToRunningServer()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString file = dir.filePath(QStringLiteral("session.resora"));
        {
            QFile f(file);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("placeholder");
        }
        const QString abs = QFileInfo(file).absoluteFilePath();

        const QString name = uniqueName();
        InstanceServer server;
        QVERIFY(server.listen(name));
        QSignalSpy opened(&server, &InstanceServer::openRequested);

        ForwardResult result = ForwardResult::Failed;
        ScopedClientThread client([&] { result = forwardOpenRequest(name, abs, 3000); });
        const bool got = opened.wait(5000);
        client.wait();

        QCOMPARE(result, ForwardResult::Forwarded);
        QVERIFY(got);
        QCOMPARE(opened.count(), 1);
        QCOMPARE(opened.first().first().toString(), abs);
    }

    // A handler that blocks (like a modal "Open dashboard" dialog) must not hold up the handoff: the
    // second process has to see the forward complete within its own short timeout.
    void forwardCompletesWhileHandlerBlocks()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString file = dir.filePath(QStringLiteral("blocked.resora"));
        {
            QFile f(file);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("placeholder");
        }
        const QString abs = QFileInfo(file).absoluteFilePath();

        const QString name = uniqueName();
        InstanceServer server;
        QVERIFY(server.listen(name));
        int handled = 0;
        connect(&server, &InstanceServer::openRequested, &server, [&handled](const QString &) {
            ++handled;
            QTest::qWait(1500);  // stands in for a modal dialog running its own event loop
        });

        ForwardResult result = ForwardResult::Failed;
        ScopedClientThread client([&] { result = forwardOpenRequest(name, abs, 500); });
        // Wait before any assertion: returning with a running thread touching stack locals is undefined.
        const bool got = QTest::qWaitFor([&handled] { return handled == 1; }, 5000);
        client.wait();
        QVERIFY(got);
        QCOMPARE(result, ForwardResult::Forwarded);
    }

    void missingFileIsForwardedButIgnored()
    {
        const QString name = uniqueName();
        InstanceServer server;
        QVERIFY(server.listen(name));
        QSignalSpy opened(&server, &InstanceServer::openRequested);

        const QString missing = QStringLiteral("C:/definitely/missing/none.resora");
        ForwardResult result = ForwardResult::Failed;
        ScopedClientThread client([&] { result = forwardOpenRequest(name, missing, 3000); });
        // Keep this thread's loop (the server) running until the sender returns: a fixed sleep followed by
        // client.wait() starves the server when the client thread is slow to start.
        QTRY_VERIFY_WITH_TIMEOUT(client.thread->isFinished(), 15000);
        client.wait();
        // The server reacts one loop turn after acknowledging; give it that turn before counting.
        QTest::qWait(200);

        QCOMPARE(result, ForwardResult::Forwarded);
        QCOMPARE(opened.count(), 0);
    }

    void activateRequestCodecRoundTrip()
    {
        const QByteArray line = encodeActivateRequest();
        QVERIFY(line.endsWith('\n'));
        QVERIFY(decodeActivateRequest(line));
        QVERIFY(decodeActivateRequest(line.chopped(1)));
        // An activate line is never an open request, and an open line is never an activate request.
        QCOMPARE(decodeOpenRequest(line), QString());
        QVERIFY(!decodeActivateRequest(encodeOpenRequest(QStringLiteral("C:/a.resora"))));
        QVERIFY(!decodeActivateRequest(R"({"protocol":"resora-open","version":1,"activate":false})"));
        QVERIFY(!decodeActivateRequest(R"({"protocol":"other","version":1,"activate":true})"));
    }

    void activateRequestEmitsActivateNotOpen()
    {
        const QString name = uniqueName();
        InstanceServer server;
        QVERIFY(server.listen(name));
        QSignalSpy activated(&server, &InstanceServer::activateRequested);
        QSignalSpy opened(&server, &InstanceServer::openRequested);

        ForwardResult result = ForwardResult::Failed;
        ScopedClientThread client([&] { result = forwardActivateRequest(name, 3000); });
        const bool got = activated.wait(5000);
        client.wait();

        QCOMPARE(result, ForwardResult::Forwarded);
        QVERIFY(got);
        QCOMPARE(activated.count(), 1);
        QCOMPARE(opened.count(), 0);
    }

    void senderIsAcknowledgedEvenWhileReceiverIsBusy()
    {
        // The receiver reacts with a long nested event loop (as a modal dialog would). The sender must
        // still see Forwarded promptly, otherwise it wrongly starts a second window.
        const QString name = uniqueName();
        InstanceServer server;
        QVERIFY(server.listen(name));
        QSignalSpy activated(&server, &InstanceServer::activateRequested);
        QObject::connect(&server, &InstanceServer::activateRequested, &server, [] { QTest::qWait(3000); });

        ForwardResult result = ForwardResult::Failed;
        ScopedClientThread client([&] { result = forwardActivateRequest(name, 1000); });
        // Wait before any assertion: returning with a running thread touching stack locals is undefined.
        const bool got = activated.wait(5000);
        client.wait();
        QVERIFY(got);
        QCOMPARE(result, ForwardResult::Forwarded);
    }

    void serverWithoutAcknowledgementIsNotForwarded()
    {
        // A server that reads the request and closes without the "ok" acknowledgement must not count as
        // a handoff: the sender cannot tell whether the request was actually acted on.
        const QString name = uniqueName();
        QLocalServer raw;
        raw.setSocketOptions(QLocalServer::UserAccessOption);
        QVERIFY(raw.listen(name));
        ForwardResult result = ForwardResult::Forwarded;
        ScopedClientThread client([&] { result = forwardActivateRequest(name, 2000); });
        QTRY_VERIFY_WITH_TIMEOUT(raw.hasPendingConnections(), 3000);
        QLocalSocket *sock = raw.nextPendingConnection();
        // Read the full request first, so the only missing piece is the acknowledgement.
        QByteArray got;
        QElapsedTimer waited;
        waited.start();
        while (!got.contains('\n') && waited.elapsed() < 2000) {
            sock->waitForReadyRead(100);
            got += sock->readAll();
        }
        QVERIFY(got.contains('\n'));
        sock->disconnectFromServer();  // closes without writing the acknowledgement
        client.wait();
        QCOMPARE(result, ForwardResult::Failed);
        delete sock;
    }

    void unresponsiveReceiverFallsBackWithinTimeout()
    {
        // A server that listens but never reads: the sender must give up within its timeout (no hang).
        const QString name = uniqueName();
        InstanceServer server;
        QVERIFY(server.listen(name));
        QLocalServer silent;
        silent.setSocketOptions(QLocalServer::UserAccessOption);
        // Use a raw server on a second name for the hang: connect to it and never read.
        const QString hungName = name + QStringLiteral("-hung");
        QVERIFY(silent.listen(hungName));
        // Measure only the sender's own call, inside the client thread. Timing the whole test would also
        // count this thread's accept-pump wait below, which is not part of the sender's behaviour.
        ForwardResult result = ForwardResult::Forwarded;
        qint64 senderElapsedMs = -1;
        ScopedClientThread client([&] {
            QElapsedTimer timer;
            timer.start();
            result = forwardActivateRequest(hungName, 500);
            senderElapsedMs = timer.elapsed();
        });
        // Accept but never read or close, so the sender cannot get its disconnect.
        QTRY_VERIFY_WITH_TIMEOUT(silent.hasPendingConnections(), 3000);
        QLocalSocket *held = silent.nextPendingConnection();
        client.wait();
        // Three steps of at most 500 ms each (connect, write, disconnect) give about 1.5 s; 3 s leaves room for load.
        QVERIFY(senderElapsedMs >= 0 && senderElapsedMs < 3000);
        QVERIFY(result != ForwardResult::Forwarded);
        delete held;
    }
};

QTEST_MAIN(TstSingleInstance)
#include "tst_singleinstance.moc"
