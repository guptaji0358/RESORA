#include "singleinstance/instanceclient.h"

#include <QLocalSocket>

#include "singleinstance/openrequest.h"

namespace singleinstance {

static ForwardResult sendLine(const QString &serverName, const QByteArray &request, int timeoutMs)
{
    QLocalSocket socket;
    socket.connectToServer(serverName);
    if (!socket.waitForConnected(timeoutMs)) {
        // ServerNotFoundError: no instance is listening. Any other error: treat as not forwarded.
        return socket.error() == QLocalSocket::ServerNotFoundError ? ForwardResult::NoRunningInstance
                                                                    : ForwardResult::Failed;
    }
    if (socket.write(request) != request.size())
        return ForwardResult::Failed;
    // The running instance writes an acknowledgement after it has read the request. A bare disconnect is
    // not proof of handoff: waiting on bytesWritten/disconnected raced with the server closing the pipe.
    QByteArray reply;
    while (!reply.contains('\n')) {
        if (socket.bytesAvailable() == 0 && !socket.waitForReadyRead(timeoutMs))
            break;
        reply += socket.readAll();
    }
    if (reply != QByteArray(kAcknowledgement))
        return ForwardResult::Failed;
    return ForwardResult::Forwarded;
}

ForwardResult forwardOpenRequest(const QString &serverName, const QString &absolutePath, int timeoutMs)
{
    return sendLine(serverName, encodeOpenRequest(absolutePath), timeoutMs);
}

ForwardResult forwardActivateRequest(const QString &serverName, int timeoutMs)
{
    return sendLine(serverName, encodeActivateRequest(), timeoutMs);
}

}  // namespace singleinstance
