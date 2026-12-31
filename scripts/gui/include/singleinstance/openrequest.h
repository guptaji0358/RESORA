// Wire format for handing a .resora path from a second RESORA process to the running one.
// Pure Qt Core: no sockets, no widgets. One JSON object per line (UTF-8), e.g.
//   {"protocol":"resora-open","version":1,"path":"C:/Dashboards/a.resora"}\n
#pragma once

#include <QByteArray>
#include <QString>

namespace singleinstance {

inline constexpr int kOpenRequestVersion = 1;
// Hard cap on one request line; anything longer is rejected (protects the server from unbounded input).
inline constexpr int kMaxRequestBytes = 64 * 1024;

// Builds one request line (including the trailing '\n'). `absolutePath` must be an absolute path.
QByteArray encodeOpenRequest(const QString &absolutePath);

// Parses one request line (with or without the trailing '\n'). Returns the path only when the line is
// a valid v1 open request AND the path is absolute and ends in ".resora" (case-insensitive).
// Existence on disk is NOT checked here; the server does that before acting.
// Returns an empty string on any problem.
QString decodeOpenRequest(const QByteArray &line);

// Builds the "bring the running window forward" line sent by a launch that has no .resora to open.
// Same envelope as an open request with "activate":true and no path.
QByteArray encodeActivateRequest();

// True only for a valid v1 activate request line (with or without the trailing '\n').
bool decodeActivateRequest(const QByteArray &line);

// The running instance writes this line after it has read a request and before it closes the connection.
// The sender reports "Forwarded" only after receiving it (a bare disconnect is not proof of handoff).
inline constexpr char kAcknowledgement[] = "ok\n";

}  // namespace singleinstance
