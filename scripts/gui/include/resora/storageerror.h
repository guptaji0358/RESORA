#pragma once
// Classification of OS write errors (Phase 7). Qt does not expose the native error code of a failed
// QFile/QSaveFile call, so failureCodeFromLastError() reads the OS error right after the failed call
// (best effort). Qt Core only.
#include <QtGlobal>

namespace resora {

// True for the Windows codes that mean "the volume is full": ERROR_DISK_FULL (112) and
// ERROR_HANDLE_DISK_FULL (39).
bool isDiskFullError(quint32 code);

// The OS error of the most recent failed call, never 0 (1 when the OS reported none).
quint32 failureCodeFromLastError();

}  // namespace resora
