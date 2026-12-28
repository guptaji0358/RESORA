#include "singleinstance/instanceserver.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QLocalServer>
#include <QLocalSocket>
#include <QTimer>

#include "singleinstance/openrequest.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <string>
#endif

namespace singleinstance {

namespace {
// A client that does not finish its line within this time is dropped (no hung connections).
constexpr int kClientTimeoutMs = 5000;
}  // namespace

InstanceServer::InstanceServer(QObject *parent)
    : QObject(parent), server_(new QLocalServer(this))
{
    server_->setSocketOptions(QLocalServer::UserAccessOption);
    connect(server_, &QLocalServer::newConnection, this, &InstanceServer::onNewConnection);
}

QString InstanceServer::defaultServerName()
{
    const QString user = qEnvironmentVariable("USERNAME");
    return QStringLiteral("RESORA-single-instance-v1-") + (user.isEmpty() ? QStringLiteral("user") : user);
}

bool InstanceServer::listen(const QString &serverName)
{
#ifdef Q_OS_WIN
    // Ownership is decided by a named mutex, not by the pipe: a second QLocalServer may otherwise
    // listen on the same name. The mutex is released by the OS when this process ends.
    if (!mutex_) {
        const std::wstring mutexName = (QStringLiteral("Local\\") + serverName).toStdWString();
        HANDLE handle = CreateMutexW(nullptr, FALSE, mutexName.c_str());
        if (!handle)
            return false;
        if (GetLastError() == ERROR_ALREADY_EXISTS) {
            CloseHandle(handle);
            return false;  // another RESORA instance owns the name
        }
        mutex_ = handle;
    }
#endif
    if (server_->isListening())
        return true;
    return server_->listen(serverName);
}

bool InstanceServer::isListening() const
{
    return server_->isListening();
}

void InstanceServer::close()
{
    server_->close();
}

InstanceServer::~InstanceServer()
{
#ifdef Q_OS_WIN
    if (mutex_)
        CloseHandle(static_cast<HANDLE>(mutex_));
#endif
}

void InstanceServer::onNewConnection()
{
    while (QLocalSocket *socket = server_->nextPendingConnection()) {
        // The socket is owned by the server; it is removed once it disconnects or times out.
        socket->setParent(this);
        connect(socket, &QLocalSocket::readyRead, this, [this, socket] { onReadyRead(socket); });
        connect(socket, &QLocalSocket::disconnected, this, [this, socket] {
            buffers_.remove(socket);
            socket->deleteLater();
        });
        QTimer::singleShot(kClientTimeoutMs, socket, [socket] {
            if (socket->state() != QLocalSocket::UnconnectedState)
                socket->abort();
        });
        onReadyRead(socket);  // data may already be waiting
    }
}

void InstanceServer::onReadyRead(QLocalSocket *socket)
{
    // Only one line per connection; the buffer is capped so a client cannot grow it without bound.
    QByteArray &buffered = buffers_[socket];
    buffered += socket->readAll();
    if (buffered.size() > kMaxRequestBytes) {
        socket->abort();
        return;
    }
    const int nl = buffered.indexOf('\n');
    if (nl < 0)
        return;  // wait for the rest of the line
    const QByteArray line = buffered.left(nl + 1);
    buffers_.remove(socket);
    // Acknowledge and close the connection before reacting: the sender waits for the acknowledgement, and the reaction may open a
    // modal dialog that runs a nested event loop for a long time.
    // Acknowledge before closing: the sender reports a handoff only when it reads this line.
    socket->write(kAcknowledgement, static_cast<qint64>(sizeof(kAcknowledgement) - 1));
    socket->flush();
    socket->disconnectFromServer();
    // Do not touch `socket` after this point: a reaction may run a nested event loop (a modal dialog),
    // which can delete the socket through its queued deleteLater().
    if (decodeActivateRequest(line)) {
        emit activateRequested();
    } else {
        // Re-check on this side: the file must still exist; a bad request is ignored (never an error dialog).
        const QString path = decodeOpenRequest(line);
        if (!path.isEmpty() && QFileInfo(path).isFile())
            emit openRequested(path);
    }
}

}  // namespace singleinstance
