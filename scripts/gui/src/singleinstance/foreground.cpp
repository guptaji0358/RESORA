#include "singleinstance/foreground.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace singleinstance {

bool bringToForeground(quintptr windowId)
{
#ifdef Q_OS_WIN
    HWND hwnd = reinterpret_cast<HWND>(windowId);
    if (!hwnd || !IsWindow(hwnd))
        return false;
    HWND fg = GetForegroundWindow();
    DWORD fgThread = fg ? GetWindowThreadProcessId(fg, nullptr) : 0;
    const DWORD self = GetCurrentThreadId();
    // Sharing input with the current foreground thread lets SetForegroundWindow succeed.
    const bool attached = fgThread != 0 && fgThread != self && AttachThreadInput(self, fgThread, TRUE);
    ShowWindow(hwnd, IsIconic(hwnd) ? SW_RESTORE : SW_SHOW);
    BringWindowToTop(hwnd);
    SetForegroundWindow(hwnd);
    if (attached)
        AttachThreadInput(self, fgThread, FALSE);
    if (GetForegroundWindow() == hwnd)
        return true;
    // Refused: ask for attention instead of silently doing nothing.
    FLASHWINFO info{};
    info.cbSize = sizeof(info);
    info.hwnd = hwnd;
    info.dwFlags = FLASHW_ALL | FLASHW_TIMERNOFG;
    info.uCount = 3;
    FlashWindowEx(&info);
    return false;
#else
    Q_UNUSED(windowId);
    return false;
#endif
}

}  // namespace singleinstance
