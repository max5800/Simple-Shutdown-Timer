#pragma once

#include "timer.hpp"
#include <windows.h>
#include <array>
#include <string>

namespace sst {
// Do not lose a fraction of the requested duration at either end of a run.
constexpr std::uint64_t awake_milliseconds(std::uint64_t ticks, bool starting) {
    constexpr std::uint64_t ticks_per_ms = 10000; // Windows uses units of 100 ns.
    return ticks / ticks_per_ms + (starting && ticks % ticks_per_ms != 0 ? 1u : 0u);
}

struct Dialog {
    Timer timer;
    std::uint64_t (*clock_ms)(bool starting);
    std::optional<Request> initial;
    void (*show_error)(HWND, const wchar_t*);
    std::uint32_t shown = 0;
    bool dispatching = false;
    std::array<bool, 3> rejected_paste{};
    HANDLE activate = nullptr;
    UINT shell_restarted = 0;
    bool hidden = false;
    bool menu_open = false;
};

// Only accept the first key-down of Enter, never a keyboard auto-repeat.
void route_message(HWND window, MSG& message);
int run_dialog(HINSTANCE instance, DLGPROC procedure, Dialog& state);
std::wstring paste_text(HWND field);
INT_PTR CALLBACK dialog_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
} // namespace sst
