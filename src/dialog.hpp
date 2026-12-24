#pragma once

#include "timer.hpp"
#include <windows.h>

namespace sst {
struct Dialog {
    Timer timer;
    std::uint64_t (*clock_ms)();
    std::optional<Request> initial;
    void (*show_error)(HWND, const wchar_t*);
    std::uint32_t original = 0;
    std::uint32_t shown = 0;
    bool dispatching = false;
};

INT_PTR CALLBACK dialog_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
} // namespace sst
