// Brings a top-level window to the foreground when a second launch hands off to it.
// Windows only restricts SetForegroundWindow for background processes; this uses the documented
// AttachThreadInput route, then falls back to a taskbar flash the user can click.
#pragma once

#include <QtGlobal>

namespace singleinstance {

// `windowId` is the native window handle (QWidget::winId()). Returns true if the window is now foreground.
bool bringToForeground(quintptr windowId);

}  // namespace singleinstance
