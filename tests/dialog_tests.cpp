#include "dialog.hpp"
#include "power.hpp"
#include "resource.h"

#include <array>
#include <cstdlib>
#include <string>
#include <vector>

namespace {
using namespace sst;
std::uint64_t now_ms = 100;
std::vector<Action> requests;
int errors = 0;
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
        SendMessageW(window, WM_CLOSE, 0, 0);
        CHECK(!state.timer.running());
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
    CHECK(SetDlgItemTextW(window, IDC_SECONDS, L"5"));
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
    CHECK(!state.timer.running() && text(window, IDC_SECONDS) == L"5");
    now_ms += 5000;
    tick(old_id);
    CHECK(requests.empty());

    constexpr std::array choices{Action::Logoff, Action::Reboot, Action::Shutdown,
                                 Action::Hibernate, Action::Sleep};
    for (std::size_t i = 0; i < choices.size(); ++i) {
        CHECK(SendDlgItemMessageW(window, IDC_ACTION, CB_SETCURSEL, i, 0) >= 0);
        click();
        const auto id = static_cast<UINT_PTR>(state.timer.generation());
        now_ms += 5000;
        tick(old_id);
        CHECK(requests.size() == i);
        tick(id);
        tick(id);
        CHECK(requests.size() == i + 1 && requests.back() == choices[i]);
        CHECK(!state.timer.running() && IsWindowEnabled(GetDlgItem(window, IDC_ACTION)));
    }
    SendMessageW(window, WM_CLOSE, 0, 0);
    return TRUE;
}
} // namespace

std::wstring sst::request_power(Action action) {
    requests.push_back(action);
    return {};
}

int WINAPI wWinMain(_In_ HINSTANCE instance, _In_opt_ HINSTANCE, _In_ PWSTR, _In_ int) {
    Dialog state{{}, [] { return now_ms; }, std::nullopt, [](HWND, const wchar_t*) { ++errors; }};
    for (int i = 0; i < 2; ++i) {
        CHECK(DialogBoxParamW(instance, MAKEINTRESOURCEW(IDD_TIMER), nullptr, exercise,
                              reinterpret_cast<LPARAM>(&state)) == 0);
        CHECK(requests.size() == 5);
        state.initial = parse_argument(L"02:30:00");
        CHECK(state.initial.has_value());
    }
    return 0;
}
