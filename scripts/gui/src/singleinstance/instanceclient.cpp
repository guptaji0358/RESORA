#include "singleinstance/instanceclient.h"

#include <QLocalSocket>

#include "singleinstance/openrequest.h"

namespace singleinstance {

ForwardResult forwardOpenRequest(const QString &serverName, const QString &absolutePath, int timeoutMs)
{
    const QByteArray request = encodeOpenRequest(absolutePath);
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

}  // namespace singleinstance
