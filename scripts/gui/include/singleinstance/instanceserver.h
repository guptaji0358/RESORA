// Receiving side of single-instance forwarding: a QLocalServer owned by the running app.
// Each client sends one open request line (see openrequest.h); valid ones are reported via openRequested.
#pragma once

#include <QByteArray>
#include <QHash>
#include <QObject>
#include <QString>

class QLocalServer;
class QLocalSocket;

namespace singleinstance {

class InstanceServer : public QObject
{
    Q_OBJECT
public:
    explicit InstanceServer(QObject *parent = nullptr);
    ~InstanceServer() override;

    // Name of the per-user local server (Windows named pipe); the same for every RESORA process of this user.
    static QString defaultServerName();

    // Starts listening on `serverName`. Returns false if another process already owns the name or on error.
    bool listen(const QString &serverName);
    bool isListening() const;
    void close();

signals:
    // Emitted with a validated absolute .resora path that exists as a file at receive time.
    void openRequested(const QString &path);
    // Emitted for a valid activate request: a later launch wants this window brought forward.
    void activateRequested();

private:
    void onNewConnection();
    void onReadyRead(QLocalSocket *socket);

    QLocalServer *server_;
    QHash<QLocalSocket *, QByteArray> buffers_;  // partial request lines, one per open connection
    void *mutex_ = nullptr;                      // Windows HANDLE of the ownership mutex (null until listen)
};

}  // namespace singleinstance
