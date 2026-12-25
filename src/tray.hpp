#pragma once

#include <windows.h>

namespace sst {
// The icon only exists while the dialog is hidden. The countdown never belongs to the shell.
constexpr UINT tray_message = WM_APP + 20;
bool add_icon(HWND window, bool running);
void remove_icon(HWND window);
UINT tray_menu(HWND window, bool running, WPARAM anchor);
} // namespace sst
