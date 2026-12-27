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
    if (socket.write(request) != request.size() || !socket.waitForBytesWritten(timeoutMs))
        return ForwardResult::Failed;
    // The server closes the connection after it has read the line; waiting for that means the
    // request was consumed before this process exits.
    if (!socket.waitForDisconnected(timeoutMs))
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
