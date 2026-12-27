// Sending side: a second RESORA process asks the running instance to open a .resora path.
#pragma once

#include <QString>

namespace singleinstance {

enum class ForwardResult {
    Forwarded,       // the running instance accepted the request (it closes our connection after reading)
    NoRunningInstance,  // nothing listening under the server name: the caller should start normally
    Failed,          // something answered but the handoff did not complete (timeout, write error)
};

// Connects to the running instance's server and sends one open request for `absolutePath`.
// Each socket step (connect, write, disconnect) waits at most `timeoutMs`, so the call returns within
// about three times `timeoutMs` and never waits indefinitely. A single shared deadline was tried and
// rejected: under load it reports Failed, which makes the caller start a second window.
ForwardResult forwardOpenRequest(const QString &serverName, const QString &absolutePath, int timeoutMs = 1500);

// Asks the running instance to bring its window forward (a launch with nothing to open).
ForwardResult forwardActivateRequest(const QString &serverName, int timeoutMs = 1500);

}  // namespace singleinstance
