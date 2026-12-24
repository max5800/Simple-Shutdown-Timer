#include "dialog.hpp"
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
                            UINT_PTR id, DWORD_PTR) {
    if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(field, field_proc, id);
    } else if (message == WM_PASTE) {
        if (GetWindowLongPtrW(field, GWL_STYLE) & ES_READONLY) {
            return 0;
        }
        // A single-line edit can silently discard everything after a newline.
        const auto text = paste_text(field);
        if (text.empty() || text.size() > 2 || text.find_first_not_of(L"0123456789") != std::wstring::npos) {
            MessageBeep(MB_ICONWARNING);
            return 0;
        }
        return SendMessageW(field, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(text.c_str()));
    }
    return DefSubclassProc(field, message, wparam, lparam);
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
    if (!state.timer.start(request, state.clock_ms())) {
        return false;
    }
    if (!SetTimer(window, timer_id(state), 200, nullptr)) {
        state.timer.stop();
        return false;
    }
    state.shown = state.original = request.seconds;
    show_duration(window, request.seconds);
    editing(window, false);
    return true;
}

void stop(HWND window, Dialog& state) {
    if (state.timer.stop()) {
        KillTimer(window, timer_id(state));
        show_duration(window, state.original);
        editing(window, true);
    }
}

void tick(HWND window, Dialog& state, UINT_PTR id) {
    if (!state.timer.running() || id != timer_id(state)) {
        return;
    }
    const auto now = state.clock_ms();
    const auto left = state.timer.remaining(now);
    if (left != state.shown) {
        show_duration(window, left);
        state.shown = left;
    }
    if (const auto action = state.timer.expire(id, now)) {
        KillTimer(window, id);
        // An OS call can pump messages. Do not allow a second action or a false Stop.
        state.dispatching = true;
        EnableWindow(GetDlgItem(window, IDC_START), FALSE);
        SetDlgItemTextW(window, IDC_START, L"...");
        const auto error = request_power(*action);
        if (!error.empty()) {
            if (IsIconic(window)) {
                ShowWindow(window, SW_RESTORE);
            }
            state.show_error(window, error.c_str());
        }
        show_duration(window, state.original);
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
    if (message.message == WM_KEYDOWN && message.wParam == VK_RETURN &&
        (message.lParam & (1L << 30)) != 0) {
        return;
    }
    if (!IsDialogMessageW(window, &message)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

int run_dialog(HINSTANCE instance, DLGPROC procedure, Dialog& state) {
    const HWND window = CreateDialogParamW(instance, MAKEINTRESOURCEW(IDD_TIMER), nullptr,
                                          procedure, reinterpret_cast<LPARAM>(&state));
    if (!IsWindow(window)) {
        return 1;
    }
    ShowWindow(window, SW_SHOWNORMAL);
    MSG message{};
    while (IsWindow(window)) {
        const auto result = GetMessageW(&message, nullptr, 0, 0);
        if (result <= 0) {
            state.timer.stop();
            DestroyWindow(window);
            return result == 0 ? 0 : 1;
        }
        route_message(window, message);
    }
    return 0;
}

INT_PTR CALLBACK dialog_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_INITDIALOG) {
        auto& state = *reinterpret_cast<Dialog*>(lparam);
        SetWindowLongPtrW(window, DWLP_USER, lparam);
        for (const int id : fields) {
            if (!SetWindowSubclass(GetDlgItem(window, id), field_proc, 1, 0)) {
                DestroyWindow(window);
                return TRUE;
            }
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
    switch (message) {
    case WM_TIMER:
        tick(window, *state, wparam);
        return TRUE;
    case WM_COMMAND:
        if (LOWORD(wparam) == IDC_START || LOWORD(wparam) == IDOK) {
            if (state->dispatching) {
                return TRUE;
            }
            if (state->timer.running()) {
                stop(window, *state);
            } else if (const auto request = read_request(window)) {
                if (!start(window, *state, *request)) {
                    state->show_error(window, L"Could not start the countdown.");
                }
            } else {
                state->show_error(window, L"Enter a nonzero duration. Hours: 0-99. Minutes and seconds: 0-59.");
            }
            return TRUE;
        }
        if (LOWORD(wparam) != IDCANCEL) {
            return FALSE;
        }
        [[fallthrough]];
    case WM_CLOSE:
        if (!state->dispatching) {
            stop(window, *state);
            DestroyWindow(window);
        }
        return TRUE;
    }
    return FALSE;
}
} // namespace sst

#ifndef SST_TEST_DIALOG
namespace {
std::uint64_t awake_ms() {
    // Excludes sleep and hibernation: waking up must not trigger an overdue shutdown.
    ULONGLONG ticks = 0;
    QueryUnbiasedInterruptTime(&ticks);
    return ticks / 10000;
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
