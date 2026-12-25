#include "tray.hpp"
#include "resource.h"
#include <shellapi.h>
#include <cwchar>

namespace sst {
namespace {
NOTIFYICONDATAW icon(HWND window) {
    NOTIFYICONDATAW data{};
    data.cbSize = sizeof(data);
    data.hWnd = window;
    data.uID = 1;
    return data;
}
} // namespace

bool add_icon(HWND window, bool running) {
    auto data = icon(window);
    data.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE | NIF_SHOWTIP;
    data.uCallbackMessage = tray_message;
    data.hIcon = reinterpret_cast<HICON>(SendMessageW(window, WM_GETICON, ICON_SMALL, 0));
    wcscpy_s(data.szTip, running ? L"Simple Shutdown Timer - running. Click to show or right-click to stop."
                                : L"Simple Shutdown Timer - idle. Click to show or right-click to exit.");
    if (!data.hIcon || !Shell_NotifyIconW(NIM_ADD, &data)) {
        return false;
    }
    data.uVersion = NOTIFYICON_VERSION_4;
    if (!Shell_NotifyIconW(NIM_SETVERSION, &data)) {
        remove_icon(window);
        return false;
    }
    return true;
}

void remove_icon(HWND window) {
    auto data = icon(window);
    Shell_NotifyIconW(NIM_DELETE, &data);
}

UINT tray_menu(HWND window, bool running, WPARAM anchor) {
    const HMENU menu = CreatePopupMenu();
    if (!menu) {
        return IDM_SHOW;
    }
    POINT point{static_cast<short>(LOWORD(anchor)), static_cast<short>(HIWORD(anchor))};
    if (point.x == -1 && point.y == -1) {
        GetCursorPos(&point);
    }
    UINT command = IDM_SHOW;
    if (AppendMenuW(menu, MF_STRING, IDM_SHOW, L"&Show Window") &&
        (!running || AppendMenuW(menu, MF_STRING, IDM_STOP, L"S&top")) &&
        AppendMenuW(menu, MF_STRING, IDM_EXIT, running ? L"Stop and E&xit" : L"E&xit")) {
        SetForegroundWindow(window);
        command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, point.x, point.y, 0, window, nullptr);
        PostMessageW(window, WM_NULL, 0, 0);
    }
    DestroyMenu(menu);
    return command;
}
} // namespace sst
