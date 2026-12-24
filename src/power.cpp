#include "power.hpp"

#ifndef SST_FAKE_WIN32
#include <windows.h>
#include <powrprof.h>
#endif

namespace sst {
namespace {

class ShutdownPrivilege {
public:
    ShutdownPrivilege() = default;
    ShutdownPrivilege(const ShutdownPrivilege&) = delete;
    ShutdownPrivilege& operator=(const ShutdownPrivilege&) = delete;

    [[nodiscard]] DWORD enable() noexcept {
        TOKEN_PRIVILEGES requested{};
        requested.PrivilegeCount = 1;
        requested.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        if (!LookupPrivilegeValueW(nullptr, L"SeShutdownPrivilege", &requested.Privileges[0].Luid) ||
            !OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token_)) {
            return GetLastError();
        }

        // Even a successful call can report ERROR_NOT_ALL_ASSIGNED. PreviousState
        // contains only changed privileges, so an already enabled one stays enabled.
        DWORD length = 0;
        if (!AdjustTokenPrivileges(token_, FALSE, &requested, sizeof(previous_), &previous_, &length)) {
            return GetLastError();
        }
        restore_ = previous_.PrivilegeCount != 0;
        return GetLastError();
    }

    ~ShutdownPrivilege() {
        if (restore_) {
            AdjustTokenPrivileges(token_, FALSE, &previous_, 0, nullptr, nullptr);
        }
        if (token_) {
            CloseHandle(token_);
        }
    }

private:
    HANDLE token_{};
    TOKEN_PRIVILEGES previous_{};
    bool restore_ = false;
};

std::wstring failure(const wchar_t* advice, DWORD error) {
    return std::wstring(advice) + L" (Windows error " + std::to_wstring(error) + L".)";
}

} // namespace

std::wstring request_power(Action action) {
    switch (action) {
    case Action::Logoff:
        // Logoff does not need SeShutdownPrivilege. EWX_LOGOFF is zero.
        if (!ExitWindowsEx(EWX_LOGOFF, 0)) {
            return failure(L"Could not log off. Check your Windows session.", GetLastError());
        }
        return {};
    case Action::Hibernate:
        if (!IsPwrHibernateAllowed()) {
            return L"Hibernate is unavailable. Check hibernation support and Windows power settings.";
        }
        break;
    case Action::Sleep:
        if (!IsPwrSuspendAllowed()) {
            return L"Sleep is unavailable. Check sleep support and Windows power settings.";
        }
        break;
    case Action::Reboot:
    case Action::Shutdown:
        break;
    default:
        return L"Unknown action. Select an action from the list.";
    }

    ShutdownPrivilege privilege;
    if (const DWORD error = privilege.enable(); error != ERROR_SUCCESS) {
        return failure(L"Check that your account has the 'Shut down the system' right.", error);
    }

    if (action == Action::Hibernate || action == Action::Sleep) {
        if (!SetSuspendState(action == Action::Hibernate, FALSE, FALSE)) {
            return failure(L"Windows rejected the request. Check your power settings.", GetLastError());
        }
    } else {
        // This is an interactive desktop application, not a remote shutdown service.
        // ExitWindowsEx permits a local power-off without forcing applications to exit.
        const UINT flags = action == Action::Reboot ? EWX_REBOOT : EWX_POWEROFF;
        if (!ExitWindowsEx(flags, SHTDN_REASON_MAJOR_OTHER | SHTDN_REASON_FLAG_PLANNED)) {
            return failure(L"Windows rejected the request. Check for a pending shutdown or restart.",
                           GetLastError());
        }
    }
    return {};
}

} // namespace sst
