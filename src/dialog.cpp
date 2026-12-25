#include "dialog.hpp"
#include "tray.hpp"
#include "power.hpp"
#include "resource.h"

#include <shellapi.h>
#include <commctrl.h>
#include <algorithm>
#include <array>
#include <string>

namespace sst {
namespace {
#ifndef SST_TEST_DIALOG
constexpr wchar_t title[] = L"Simple Shutdown Timer";
#endif
constexpr std::array fields{IDC_HOURS, IDC_MINUTES, IDC_SECONDS};

// Non-shared handles let each size follow the window's monitor DPI.
void update_icons(HWND window, UINT dpi) {
    for (const int kind : {ICON_SMALL, ICON_BIG}) {
        HICON next = nullptr;
        if (dpi) {
            const int size = GetSystemMetricsForDpi(kind == ICON_SMALL ? SM_CXSMICON : SM_CXICON, dpi);
            next = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_TIMER),
                                                  IMAGE_ICON, size, size, 0));
            if (!next) {
                continue;
            }
        }
        const auto previous = reinterpret_cast<HICON>(SendMessageW(window, WM_SETICON, kind,
                                                                   reinterpret_cast<LPARAM>(next)));
        if (previous) {
            DestroyIcon(previous);
        }
    }
}

struct Choice { const wchar_t* name; Action action; };
constexpr Choice choices[] = {
    {L"Logoff", Action::Logoff}, {L"Reboot", Action::Reboot}, {L"Shutdown", Action::Shutdown},
    {L"Hibernate", Action::Hibernate}, {L"Sleep", Action::Sleep}
};

#ifndef SST_TEST_DIALOG
void report(HWND window, const wchar_t* message) {
    MessageBoxW(window, message, title, MB_OK | MB_ICONERROR);
}
#endif

LRESULT CALLBACK field_proc(HWND field, UINT message, WPARAM wparam, LPARAM lparam,
                            UINT_PTR id, DWORD_PTR data) {
    if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(field, field_proc, id);
    } else if (message == WM_PASTE) {
        if (GetWindowLongPtrW(field, GWL_STYLE) & ES_READONLY) {
            return 0;
        }
        // A single-line edit can silently discard everything after a newline.
        const auto text = paste_text(field);
        if (text.empty() || text.size() > 2 || text.find_first_not_of(L"0123456789") != std::wstring::npos) {
            auto& state = *reinterpret_cast<Dialog*>(data);
            state.rejected_paste[id] = true;
            SendMessageW(field, EM_SETSEL, 0, -1);
            state.show_error(GetParent(field), L"Paste one or two digits. Edit this field before starting.");
            return 0;
        }
        return SendMessageW(field, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(text.c_str()));
    }
    return DefSubclassProc(field, message, wparam, lparam);
}

LRESULT CALLBACK button_proc(HWND button, UINT message, WPARAM wparam, LPARAM lparam,
                             UINT_PTR id, DWORD_PTR data) {
    if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(button, button_proc, id);
    } else if (message == WM_LBUTTONDBLCLK) {
        // A second click following Stop must not act on the newly labelled Start.
        // The inverse (a fast Stop immediately after Start) remains available.
        const auto& state = *reinterpret_cast<Dialog*>(data);
        if (!state.timer.running()) {
            return 0;
        }
    }
    return DefSubclassProc(button, message, wparam, lparam);
}

void show_duration(HWND window, std::uint32_t seconds) {
    SetDlgItemInt(window, IDC_HOURS, seconds / 3600, FALSE);
    SetDlgItemInt(window, IDC_MINUTES, seconds / 60 % 60, FALSE);
    SetDlgItemInt(window, IDC_SECONDS, seconds % 60, FALSE);
}

void editing(HWND window, bool enabled) {
    for (int field : fields) {
        SendDlgItemMessageW(window, field, EM_SETREADONLY, !enabled, 0);
    }
    if (!enabled && GetFocus() == GetDlgItem(window, IDC_ACTION)) {
        SendMessageW(window, WM_NEXTDLGCTL, reinterpret_cast<WPARAM>(GetDlgItem(window, IDC_START)), TRUE);
    }
    EnableWindow(GetDlgItem(window, IDC_ACTION), enabled);
    SetDlgItemTextW(window, IDC_START, enabled ? L"Start" : L"Stop");
}

std::optional<Request> read_request(HWND window) {
    wchar_t text[3][4]{};
    for (std::size_t i = 0; i < fields.size(); ++i) {
        const auto control = GetDlgItem(window, fields[i]);
        const int length = GetWindowTextLengthW(control);
        if (length > 2 || GetWindowTextW(control, text[i], 4) != length) {
            return std::nullopt;
        }
    }
    const auto seconds = parse_duration(text[0], text[1], text[2]);
    const auto index = SendDlgItemMessageW(window, IDC_ACTION, CB_GETCURSEL, 0, 0);
    if (!seconds || index < 0 || static_cast<std::size_t>(index) >= std::size(choices)) {
        return std::nullopt;
    }
    return Request{choices[index].action, *seconds};
}

UINT_PTR timer_id(const Dialog& state) {
    return static_cast<UINT_PTR>(state.timer.generation());
}

bool start(HWND window, Dialog& state, Request request) {
    if (!state.timer.start(request, state.clock_ms(true))) {
        return false;
    }
    if (!SetTimer(window, timer_id(state), 200, nullptr)) {
        state.timer.stop();
        return false;
    }
    state.shown = request.seconds;
    show_duration(window, request.seconds);
    editing(window, false);
    return true;
}

void stop(HWND window, Dialog& state) {
    const auto left = state.timer.remaining(state.clock_ms(false));
    if (state.timer.stop()) {
        state.shown = left;
        KillTimer(window, timer_id(state));
        // Keep the remaining whole seconds, never the original duration.
        show_duration(window, state.shown);
        editing(window, true);
    }
}

void reveal(HWND window, Dialog& state) {
    if (state.menu_open) {
        EndMenu();
    }
    ShowWindow(window, IsIconic(window) ? SW_RESTORE : SW_SHOW);
    if (state.hidden) {
        state.hidden = false;
        remove_icon(window);
    }
    SetForegroundWindow(window);
}

void quit(HWND window, Dialog& state) {
    stop(window, state);
    if (state.menu_open) {
        EndMenu();
    }
    // Wake a synchronous exit delivered while the pump is waiting for input.
    if (DestroyWindow(window)) {
        PostQuitMessage(0);
    }
}

void tick(HWND window, Dialog& state, UINT_PTR id) {
    if (!state.timer.running() || id != timer_id(state)) {
        return;
    }
    const auto now = state.clock_ms(false);
    const auto left = state.timer.remaining(now);
    if (left != state.shown) {
        show_duration(window, left);
        state.shown = left;
    }
    if (const auto action = state.timer.expire(id, now)) {
        KillTimer(window, id);
        // An OS call can pump messages. Do not allow a second action or a false Stop.
        state.dispatching = true;
        // Cancel a press that began on Stop before the label changes back to Start.
        SendDlgItemMessageW(window, IDC_START, WM_CANCELMODE, 0, 0);
        if (GetFocus() == GetDlgItem(window, IDC_START)) {
            SendMessageW(window, WM_NEXTDLGCTL, reinterpret_cast<WPARAM>(GetDlgItem(window, IDC_HOURS)), TRUE);
        }
        EnableWindow(GetDlgItem(window, IDC_START), FALSE);
        SetDlgItemTextW(window, IDC_START, L"...");
        if (state.hidden) {
            reveal(window, state);
        }
        const auto error = request_power(*action);
        if (!error.empty()) {
            if (IsIconic(window)) {
                ShowWindow(window, SW_RESTORE);
            }
            state.show_error(window, error.c_str());
        }
        // A queued key or button release must not re-arm an expired action.
        show_duration(window, 0);
        editing(window, true);
        EnableWindow(GetDlgItem(window, IDC_START), TRUE);
        state.dispatching = false;
    }
}
} // namespace

#ifndef SST_TEST_DIALOG
std::wstring paste_text(HWND field) {
    if (!OpenClipboard(field)) {
        return {};
    }
    wchar_t buffer[3]{};
    if (const auto data = GetClipboardData(CF_UNICODETEXT)) {
        const auto capacity = GlobalSize(data) / sizeof(wchar_t);
        if (const auto* text = static_cast<const wchar_t*>(GlobalLock(data))) {
            for (std::size_t i = 0; i < capacity && i < std::size(buffer); ++i) {
                if (!text[i]) {
                    std::copy_n(text, i, buffer);
                    break;
                }
            }
            GlobalUnlock(data);
        }
    }
    CloseClipboard();
    return buffer;
}
#endif

void route_message(HWND window, MSG& message) {
    if (message.message == WM_KEYDOWN &&
        ((message.wParam == 'V' && GetKeyState(VK_CONTROL) < 0) ||
         (message.wParam == VK_INSERT && GetKeyState(VK_SHIFT) < 0))) {
        for (int id : fields) {
            if (message.hwnd == GetDlgItem(window, id)) {
                SendMessageW(message.hwnd, WM_PASTE, 0, 0);
                return; // Do not generate a second, unchecked WM_CHAR.
            }
        }
    }
    if (message.message == WM_KEYDOWN && message.wParam == 'Q' && GetKeyState(VK_CONTROL) < 0) {
        SendMessageW(window, WM_COMMAND, IDM_EXIT, 0);
        return;
    }
    if (message.message == WM_KEYDOWN && message.wParam == VK_RETURN &&
        (message.lParam & (1L << 30)) != 0) {
        return;
    }
    if (!IsDialogMessageW(window, &message)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

namespace {
constexpr UINT activate_message = WM_APP + 21;

// TrackPopupMenu runs its own message loop. Even then a second launch must
// reach the UI thread, not wait for the user to dismiss the menu first.
void CALLBACK activate_dialog(void* context, BOOLEAN) {
    PostMessageW(static_cast<HWND>(context), activate_message, 0, 0);
}
} // namespace

int run_dialog(HINSTANCE instance, DLGPROC procedure, Dialog& state) {
    const HWND window = CreateDialogParamW(instance, MAKEINTRESOURCEW(IDD_TIMER), nullptr,
                                          procedure, reinterpret_cast<LPARAM>(&state));
    if (!IsWindow(window)) {
        return 1;
    }
    HANDLE wait = nullptr;
    if (state.activate && !RegisterWaitForSingleObject(&wait, state.activate, activate_dialog,
                                                       window, INFINITE, WT_EXECUTEDEFAULT)) {
        state.timer.stop();
        DestroyWindow(window);
        state.show_error(nullptr, L"Could not set up timer recovery. No new action was scheduled.");
        return 1;
    }
    ShowWindow(window, SW_SHOWNORMAL);
    MSG message{};
    for (;;) {
        const auto result = GetMessageW(&message, nullptr, 0, 0);
        if (result <= 0) {
            state.timer.stop();
            // Drain the callback before its activation handle goes out of scope.
            const bool drained = !wait || UnregisterWaitEx(wait, INVALID_HANDLE_VALUE);
            if (IsWindow(window)) {
                DestroyWindow(window);
            }
            return result == 0 && drained ? 0 : 1;
        }
        if (IsWindow(window)) {
            route_message(window, message);
        }
    }
}

INT_PTR CALLBACK dialog_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_INITDIALOG) {
        auto& state = *reinterpret_cast<Dialog*>(lparam);
        SetWindowLongPtrW(window, DWLP_USER, lparam);
        update_icons(window, GetDpiForWindow(window));
        if (!SetWindowSubclass(GetDlgItem(window, IDC_START), button_proc, 1, lparam)) {
            DestroyWindow(window);
            return TRUE;
        }
        for (std::size_t i = 0; i < fields.size(); ++i) {
            if (!SetWindowSubclass(GetDlgItem(window, fields[i]), field_proc, i, lparam)) {
                DestroyWindow(window);
                return TRUE;
            }
        }
        state.shell_restarted = RegisterWindowMessageW(L"TaskbarCreated");
        if (const auto menu = GetSystemMenu(window, FALSE)) {
            AppendMenuW(menu, MF_STRING, IDM_SYSTEM_EXIT, L"Stop and E&xit\tCtrl+Q");
        }
        show_duration(window, 0);
        for (const auto& choice : choices) {
            if (SendDlgItemMessageW(window, IDC_ACTION, CB_ADDSTRING, 0,
                                    reinterpret_cast<LPARAM>(choice.name)) < 0) {
                DestroyWindow(window);
                return TRUE;
            }
        }
        SendDlgItemMessageW(window, IDC_ACTION, CB_SETCURSEL, 2, 0);
        if (state.initial && !start(window, state, *state.initial)) {
            state.show_error(window, L"Could not start the countdown.");
            DestroyWindow(window);
        }
        return TRUE;
    }
    auto* state = reinterpret_cast<Dialog*>(GetWindowLongPtrW(window, DWLP_USER));
    if (!state) {
        return FALSE;
    }
    if (state->shell_restarted && message == state->shell_restarted && state->hidden) {
        reveal(window, *state);
        return TRUE;
    }
    switch (message) {
    case activate_message:
        reveal(window, *state);
        return TRUE;
    case WM_DPICHANGED:
        update_icons(window, LOWORD(wparam));
        return FALSE; // Let the dialog manager handle layout.
    case WM_DESTROY:
        if (state->hidden) {
            state->hidden = false;
            remove_icon(window);
        }
        update_icons(window, 0);
        return FALSE;
    case WM_SYSCOMMAND:
        if ((wparam & 0xFFF0) != IDM_SYSTEM_EXIT) {
            return FALSE;
        }
        SendMessageW(window, WM_COMMAND, IDM_EXIT, 0);
        return TRUE;
    case tray_message:
        if (!state->hidden || state->dispatching || state->menu_open || HIWORD(lparam) != 1) {
            return TRUE;
        }
        if (LOWORD(lparam) == WM_CONTEXTMENU) {
            state->menu_open = true;
            const auto command = tray_menu(window, state->timer.running(), wparam);
            state->menu_open = false;
            if (command && state->hidden && IsWindow(window)) {
                SendMessageW(window, WM_COMMAND, command, 0);
            }
        } else if (LOWORD(lparam) == NIN_SELECT || LOWORD(lparam) == NIN_KEYSELECT ||
                   LOWORD(lparam) == WM_LBUTTONUP || LOWORD(lparam) == WM_LBUTTONDBLCLK) {
            reveal(window, *state);
        }
        return TRUE;
    case WM_TIMER:
        tick(window, *state, wparam);
        return TRUE;
    case WM_COMMAND:
        if (LOWORD(wparam) == IDM_EXIT || LOWORD(wparam) == IDM_STOP || LOWORD(wparam) == IDM_SHOW) {
            if (state->dispatching) {
                return TRUE;
            }
            if (LOWORD(wparam) == IDM_EXIT) {
                quit(window, *state);
            } else {
                if (LOWORD(wparam) == IDM_STOP) {
                    stop(window, *state);
                }
                reveal(window, *state);
            }
            return TRUE;
        }
        if (HIWORD(wparam) == EN_CHANGE) {
            for (std::size_t i = 0; i < fields.size(); ++i) {
                if (LOWORD(wparam) == fields[i]) {
                    state->rejected_paste[i] = false;
                    return TRUE;
                }
            }
        }
        if ((LOWORD(wparam) == IDC_START || LOWORD(wparam) == IDOK) && HIWORD(wparam) == BN_CLICKED) {
            if (state->dispatching || state->hidden) {
                return TRUE;
            }
            if (state->timer.running()) {
                stop(window, *state);
            } else if (const auto bad = std::find(state->rejected_paste.begin(), state->rejected_paste.end(), true);
                       bad != state->rejected_paste.end()) {
                const auto index = static_cast<std::size_t>(bad - state->rejected_paste.begin());
                const auto field = GetDlgItem(window, fields[index]);
                SetFocus(field);
                SendMessageW(field, EM_SETSEL, 0, -1);
                state->show_error(window, L"Edit the highlighted field after the rejected paste.");
            } else if (const auto request = read_request(window)) {
                if (!start(window, *state, *request)) {
                    state->show_error(window, L"Could not start the countdown.");
                }
            } else {
                state->show_error(window, L"Enter a nonzero duration. Hours: 0-99. Minutes and seconds: 0-59.");
            }
            return TRUE;
        }
        return LOWORD(wparam) == IDCANCEL; // Escape leaves the timer unchanged.
    case WM_CLOSE:
        if (!state->dispatching && !state->hidden) {
            if (state->shell_restarted && add_icon(window, state->timer.running())) {
                state->hidden = true;
                ShowWindow(window, SW_HIDE);
            } else if (state->timer.running()) {
                ShowWindow(window, SW_MINIMIZE);
            } else {
                quit(window, *state);
            }
        }
        return TRUE;
    }
    return FALSE;
}
} // namespace sst

#ifndef SST_TEST_DIALOG
namespace {
std::uint64_t awake_ms(bool starting) {
    // Excludes sleep and hibernation: waking up must not trigger an overdue shutdown.
    ULONGLONG ticks = 0;
    QueryUnbiasedInterruptTimePrecise(&ticks);
    return sst::awake_milliseconds(ticks, starting);
}
} // namespace

int WINAPI wWinMain(_In_ HINSTANCE instance, _In_opt_ HINSTANCE, _In_ PWSTR, _In_ int) {
    int count = 0;
    auto** args = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!args) {
        return 1;
    }
    sst::Dialog state{{}, awake_ms, std::nullopt, sst::report};
    if (count == 2) {
        state.initial = sst::parse_argument(args[1]);
    }
    LocalFree(args);
    if (count != 1 && !state.initial) {
        sst::report(nullptr, L"Expected HH:MM:SS or /sleepnow. No action was scheduled.");
        return 2;
    }
    // A session-local auto-reset event both arbitrates simultaneous launches and
    // wakes the existing UI. Never pass a second command to a running instance.
    const HANDLE activation = CreateEventW(nullptr, FALSE, FALSE, L"Local\\SimpleShutdownTimer.Activate.1");
    if (!activation) {
        sst::report(nullptr, L"Cannot check for an existing timer. No new action was scheduled.");
        return 1;
    }
    const bool existing = GetLastError() == ERROR_ALREADY_EXISTS;
    if (existing) {
        const bool signaled = SetEvent(activation) != FALSE;
        CloseHandle(activation);
        if (!signaled || state.initial) {
            sst::report(nullptr, L"Timer already open. No new action was scheduled.");
            return 1;
        }
        return 0;
    }
    struct CloseEvent {
        HANDLE event;
        ~CloseEvent() { CloseHandle(event); }
    } cleanup{activation};
    state.activate = activation;
    if (state.initial && state.initial->action == sst::Action::Sleep) {
        const auto error = sst::request_power(sst::Action::Sleep);
        if (!error.empty()) {
            sst::report(nullptr, error.c_str());
            return 1;
        }
        return 0;
    }
    return sst::run_dialog(instance, sst::dialog_proc, state);
}
#endif
