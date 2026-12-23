#include "resora/storageerror.h"

#include <cerrno>

#ifdef _WIN32
#include <windows.h>
#endif

namespace resora {

namespace {
constexpr quint32 kErrorDiskFull = 112;        // ERROR_DISK_FULL
constexpr quint32 kErrorHandleDiskFull = 39;   // ERROR_HANDLE_DISK_FULL
}  // namespace

bool isDiskFullError(quint32 code)
{
    return code == kErrorDiskFull || code == kErrorHandleDiskFull;
}

quint32 failureCodeFromLastError()
{
#ifdef _WIN32
    const quint32 code = quint32(GetLastError());
#else
    const quint32 code = quint32(errno);
#endif
    return code != 0 ? code : 1u;
}

}  // namespace resora
