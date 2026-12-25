#include "dialog.hpp"
#include "tray.hpp"
#include <shellapi.h>
#include "power.hpp"
#include "resource.h"

#include <array>
#include <cstdlib>
#include <string>
#include <vector>

namespace {
using namespace sst;
static_assert(awake_milliseconds(10000, true) == 1);
static_assert(awake_milliseconds(10001, true) == 2);
static_assert(awake_milliseconds(19999, false) == 1);
static_assert(awake_milliseconds(20000, false) == 2);
std::uint64_t now_ms = 100;
bool close_with_escape = false;
bool shell_available = true;
bool icon_present = false;
UINT menu_choice = 0;
std::vector<Action> requests;
int errors = 0;
std::wstring clipboard;
HWND during_call = nullptr;
constexpr UINT run_tests = WM_APP + 1;

// A nonzero process exit identifies the failed line even in a GUI-subsystem build.
#define CHECK(expr) do { if (!(expr)) { ExitProcess(__LINE__); } } while (false)

std::wstring text(HWND window, int id) {
    wchar_t buffer[32]{};
    CHECK(GetDlgItemTextW(window, id, buffer, 32) > 0);
    return buffer;
}

INT_PTR CALLBACK exercise(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_INITDIALOG) {
        CHECK(dialog_proc(window, message, wparam, lparam));
        CHECK(FindResourceW(nullptr, MAKEINTRESOURCEW(IDI_TIMER), RT_GROUP_ICON));
        const auto small = SendMessageW(window, WM_GETICON, ICON_SMALL, 0);
        const auto large = SendMessageW(window, WM_GETICON, ICON_BIG, 0);
        CHECK(small && large && small != large);
        CHECK(PostMessageW(window, run_tests, 0, 0));
        return TRUE;
    }
    if (message != run_tests) {
        return dialog_proc(window, message, wparam, lparam);
    }
    auto& state = *reinterpret_cast<Dialog*>(GetWindowLongPtrW(window, DWLP_USER));
    const auto click = [&] { SendDlgItemMessageW(window, IDC_START, BM_CLICK, 0, 0); };
    const auto tick = [&](UINT_PTR id) { SendMessageW(window, WM_TIMER, id, 0); };
    if (state.initial) {
        CHECK(state.timer.running());
        CHECK(text(window, IDC_HOURS) == L"2" && text(window, IDC_MINUTES) == L"30");
        CHECK(text(window, IDC_START) == L"Stop");
        if (close_with_escape) {
            MSG esc{};
            esc.hwnd = GetDlgItem(window, IDC_HOURS);
            esc.message = WM_KEYDOWN;
            esc.wParam = VK_ESCAPE;
            esc.lParam = 1;
            route_message(window, esc);
            CHECK(state.timer.running() && IsWindowVisible(window));
            shell_available = false;
            SendMessageW(window, WM_CLOSE, 0, 0);
            CHECK(IsIconic(window) && IsWindowVisible(window) && state.timer.running());
            shell_available = true;
            ShowWindow(window, SW_RESTORE);
        }
        const auto hide = [&] {
            SendMessageW(window, WM_CLOSE, 0, 0);
            CHECK(!IsWindowVisible(window) && state.hidden && icon_present);
        };
        hide();
        CHECK(state.timer.running());
        now_ms += 3000;
        tick(static_cast<UINT_PTR>(state.timer.generation()));
        CHECK(text(window, IDC_SECONDS) == L"57");
        SendMessageW(window, tray_message, 0, MAKELPARAM(NIN_KEYSELECT, 1));
        CHECK(IsWindowVisible(window) && !icon_present && state.timer.running());
        hide();
        menu_choice = IDM_SHOW;
        SendMessageW(window, tray_message, 0, MAKELPARAM(WM_CONTEXTMENU, 1));
        CHECK(state.timer.running() && !state.hidden && !icon_present);
        hide();
        SendMessageW(window, state.shell_restarted, 0, 0);
        CHECK(IsWindowVisible(window) && !icon_present && state.timer.running());
        hide();
        if (close_with_escape) {
            menu_choice = IDM_STOP;
            SendMessageW(window, tray_message, 0, MAKELPARAM(WM_CONTEXTMENU, 1));
            CHECK(IsWindowVisible(window) && !icon_present && !state.timer.running());
            CHECK(text(window, IDC_SECONDS) == L"57");
            hide();
        }
        menu_choice = IDM_EXIT;
        SendMessageW(window, tray_message, 0, MAKELPARAM(WM_CONTEXTMENU, 1));
        CHECK(!icon_present);
        CHECK(!state.timer.running() && !IsWindow(window));
        // Closing must wake a blocked pump without relying on unrelated input.
        MSG quit{};
        CHECK(PeekMessageW(&quit, nullptr, WM_QUIT, WM_QUIT, PM_NOREMOVE));
        CHECK(quit.message == WM_QUIT && quit.wParam == 0);
        return TRUE;
    }
    CHECK(text(window, IDC_START) == L"Start");
    CHECK(SendDlgItemMessageW(window, IDC_ACTION, CB_GETCOUNT, 0, 0) == 5);
    CHECK(SendDlgItemMessageW(window, IDC_ACTION, CB_GETCURSEL, 0, 0) == 2);
    for (const auto* invalid : {L"0", L"60", L"abc", L"12345", L"-1"}) {
        CHECK(SetDlgItemTextW(window, IDC_SECONDS, invalid));
        const int before = errors;
        click();
        CHECK(errors == before + 1 && !state.timer.running() && requests.empty());
    }
    const auto field = GetDlgItem(window, IDC_SECONDS);
    CHECK(SetDlgItemTextW(window, IDC_SECONDS, L"0"));
    SendMessageW(field, EM_SETSEL, 0, -1);
    clipboard = L"5\r\n00";
    SendMessageW(field, WM_PASTE, 0, 0);
    CHECK(text(window, IDC_SECONDS) == L"0");
    BYTE saved[256]{};
    CHECK(GetKeyboardState(saved));
    for (const int modifier : {VK_SHIFT, VK_CONTROL}) {
        BYTE keys[256]{};
        keys[modifier] = 0x80;
        CHECK(SetKeyboardState(keys));
        MSG paste{};
        paste.hwnd = field;
        paste.message = WM_KEYDOWN;
        paste.wParam = modifier == VK_SHIFT ? VK_INSERT : 'V';
        const int before = errors;
        route_message(window, paste);
        CHECK(errors == before + 1 && text(window, IDC_SECONDS) == L"0");
    }
    CHECK(SetKeyboardState(saved));
    clipboard = L"5";
    SendMessageW(field, WM_PASTE, 0, 0);
    CHECK(text(window, IDC_SECONDS) == L"5");
    const int paste_errors = errors;
    SendMessageW(field, EM_SETSEL, 0, -1);
    clipboard = L"6\r\n5";
    SendMessageW(field, WM_PASTE, 0, 0);
    CHECK(errors == paste_errors + 1 && text(window, IDC_SECONDS) == L"5");
    CHECK(SetDlgItemTextW(window, IDC_MINUTES, L"0"));
    click();
    CHECK(errors == paste_errors + 2 && !state.timer.running() && requests.empty());
    clipboard = L"5";
    SendMessageW(field, WM_PASTE, 0, 0);
    const auto button = GetDlgItem(window, IDC_START);
    const auto mouse = [&](UINT down) {
        SendMessageW(button, down, MK_LBUTTON, MAKELPARAM(7, 7));
        SendMessageW(button, WM_LBUTTONUP, 0, MAKELPARAM(7, 7));
    };
    mouse(WM_LBUTTONDOWN);
    CHECK(state.timer.running());
    mouse(WM_LBUTTONDBLCLK);
    CHECK(!state.timer.running());
    click();
    CHECK(state.timer.running());
    mouse(WM_LBUTTONDOWN);
    CHECK(!state.timer.running());
    mouse(WM_LBUTTONDBLCLK);
    CHECK(!state.timer.running() && requests.empty());
    click();
    CHECK(state.timer.running());
    SetFocus(field);
    MSG key{};
    key.hwnd = field;
    key.message = WM_KEYDOWN;
    key.wParam = VK_RETURN;
    key.lParam = 1;
    route_message(window, key);
    CHECK(!state.timer.running());
    key.lParam = (1L << 30) | 1;
    route_message(window, key);
    CHECK(!state.timer.running() && requests.empty());
    SetFocus(GetDlgItem(window, IDC_ACTION));
    key.hwnd = GetDlgItem(window, IDC_ACTION);
    key.lParam = 1;
    route_message(window, key);
    CHECK(state.timer.running() && GetFocus() == button);
    key.hwnd = button;
    route_message(window, key);
    CHECK(!state.timer.running() && requests.empty());
    click();
    CHECK(state.timer.running());
    const auto old_id = static_cast<UINT_PTR>(state.timer.generation());
    CHECK(!IsWindowEnabled(GetDlgItem(window, IDC_ACTION)));
    ShowWindow(window, SW_MINIMIZE);
    CHECK(IsIconic(window));
    now_ms += 3000;
    tick(old_id);
    ShowWindow(window, SW_RESTORE);
    CHECK(!IsIconic(window));
    CHECK(text(window, IDC_SECONDS) == L"2");
    click();
    CHECK(!state.timer.running() && text(window, IDC_SECONDS) == L"2");
    now_ms += 5000;
    tick(old_id);
    CHECK(requests.empty());

    constexpr std::array choices{Action::Logoff, Action::Reboot, Action::Shutdown,
                                 Action::Hibernate, Action::Sleep};
    for (std::size_t i = 0; i < choices.size(); ++i) {
        CHECK(SendDlgItemMessageW(window, IDC_ACTION, CB_SETCURSEL, i, 0) >= 0);
        CHECK(SetDlgItemTextW(window, IDC_SECONDS, L"5"));
        click();
        const auto id = static_cast<UINT_PTR>(state.timer.generation());
        now_ms += 5000;
        tick(old_id);
        CHECK(requests.size() == i);
        SendMessageW(button, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(7, 7));
        SetFocus(button);
        tick(id);
        CHECK(GetFocus() == GetDlgItem(window, IDC_HOURS));
        SendMessageW(button, WM_LBUTTONUP, 0, MAKELPARAM(7, 7));
        tick(id);
        CHECK(requests.size() == i + 1 && requests.back() == choices[i]);
        CHECK(!state.timer.running() && IsWindowEnabled(GetDlgItem(window, IDC_ACTION)));
    }
    CHECK(text(window, IDC_SECONDS) == L"0");
    CHECK(SetDlgItemTextW(window, IDC_SECONDS, L"5"));
    const int before = errors;
    click();
    during_call = window;
    SendMessageW(window, WM_CLOSE, 0, 0);
    CHECK(state.hidden && icon_present);
    now_ms += 5000;
    tick(static_cast<UINT_PTR>(state.timer.generation()));
    during_call = nullptr;
    CHECK(requests.size() == 6 && errors == before + 1);
    CHECK(IsWindowVisible(window) && !IsIconic(window) && !state.timer.running());
    CHECK(!state.dispatching && text(window, IDC_START) == L"Start" && !icon_present);
    CHECK(SetDlgItemTextW(window, IDC_SECONDS, L"1"));
    click();
    ShowWindow(window, SW_MINIMIZE);
    during_call = window;
    now_ms += 1000;
    tick(static_cast<UINT_PTR>(state.timer.generation()));
    during_call = nullptr;
    CHECK(requests.size() == 7 && errors == before + 2 && !IsIconic(window));
    SendMessageW(window, WM_COMMAND, IDM_EXIT, 0);
    return TRUE;
}

// Exercise a sent (not posted) WM_CLOSE while the UI thread is waiting for input.
HANDLE close_worker = nullptr;
DWORD WINAPI send_close(void* context) {
    const auto window = static_cast<HWND>(context);
    Sleep(250);
    SendMessageW(window, WM_CLOSE, 0, 0);
    return 0;
}

INT_PTR CALLBACK close_from_thread(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    const auto handled = dialog_proc(window, message, wparam, lparam);
    if (message == WM_INITDIALOG) {
        close_worker = CreateThread(nullptr, 0, send_close, window, 0, nullptr);
        CHECK(close_worker != nullptr);
    }
    return handled;
}
} // namespace

bool sst::add_icon(HWND, bool) {
    CHECK(!icon_present);
    icon_present = shell_available;
    return icon_present;
}
void sst::remove_icon(HWND) {
    CHECK(icon_present);
    icon_present = false;
}
UINT sst::tray_menu(HWND window, bool, WPARAM) {
    if (menu_choice == IDM_SHOW) {
        auto& state = *reinterpret_cast<Dialog*>(GetWindowLongPtrW(window, DWLP_USER));
        CHECK(state.menu_open && state.hidden && SetEvent(state.activate));
        const auto until = GetTickCount64() + 3000;
        while (state.hidden && GetTickCount64() < until) {
            MSG msg{};
            if (PeekMessageW(&msg, window, WM_APP, 0xBFFF, PM_REMOVE)) {
                DispatchMessageW(&msg);
            } else {
                Sleep(10);
            }
        }
        CHECK(!state.hidden && IsWindowVisible(window));
        return 0;
    }
    return menu_choice;
}

std::wstring sst::paste_text(HWND) { return clipboard; }

std::wstring sst::request_power(Action action) {
    requests.push_back(action);
    if (during_call) {
        auto& state = *reinterpret_cast<Dialog*>(GetWindowLongPtrW(during_call, DWLP_USER));
        CHECK(state.dispatching && !state.timer.running());
        SendMessageW(during_call, WM_COMMAND, IDC_START, 0);
        SendMessageW(during_call, WM_CLOSE, 0, 0);
        SendMessageW(during_call, WM_TIMER, static_cast<UINT_PTR>(state.timer.generation()), 0);
        CHECK(IsWindow(during_call) && !state.timer.running());
        return L"Simulated power failure";
    }
    return {};
}

int WINAPI wWinMain(_In_ HINSTANCE instance, _In_opt_ HINSTANCE, _In_ PWSTR, _In_ int) {
    Dialog state{{}, [](bool) { return now_ms; }, std::nullopt, [](HWND, const wchar_t*) { ++errors; }};
    state.activate = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    CHECK(state.activate);
    for (int i = 0; i < 3; ++i) {
        close_with_escape = i == 2;
        CHECK(run_dialog(instance, exercise, state) == 0);
        CHECK(requests.size() == 7);
        state.initial = parse_argument(L"02:30:00");
        CHECK(state.initial.has_value());
    }
    CloseHandle(state.activate);
    state.activate = nullptr;
    state.initial.reset();
    shell_available = false; // Idle Close exits if there is no shell to receive the icon.
    CHECK(run_dialog(instance, close_from_thread, state) == 0);
    CHECK(WaitForSingleObject(close_worker, 5000) == WAIT_OBJECT_0);
    CloseHandle(close_worker);
    CHECK(!state.timer.running() && requests.size() == 7);
    return 0;
}
