// Standalone test translation unit. Do not link the production adapter or Windows APIs.
#include "../src/power.hpp"

#include <cstdlib>
#include <iostream>

namespace {
void check(bool condition, int line) {
    if (!condition) {
        std::cerr << "OS-1 check failed at line " << line << '\n';
        std::exit(EXIT_FAILURE);
    }
}
#define CHECK(expr) check((expr), __LINE__)

using DWORD = unsigned long;
using UINT = unsigned int;
using HANDLE = int;
struct TOKEN_PRIVILEGES {
    DWORD PrivilegeCount;
    struct { int Luid; DWORD Attributes; } Privileges[1];
};
constexpr bool FALSE = false;
constexpr DWORD ERROR_SUCCESS = 0, ERROR_NOT_ALL_ASSIGNED = 1300;
constexpr DWORD TOKEN_ADJUST_PRIVILEGES = 32, TOKEN_QUERY = 8, SE_PRIVILEGE_ENABLED = 2;
constexpr UINT EWX_LOGOFF = 0, EWX_REBOOT = 2, EWX_POWEROFF = 8;
constexpr DWORD SHTDN_REASON_MAJOR_OTHER = 0, SHTDN_REASON_FLAG_PLANNED = 0x80000000UL;

struct Fake {
    bool available = true, assigned = true, enabled = false, accept = true;
    DWORD error = 0;
    int opens = 0, closes = 0, restores = 0, requests = 0;
    UINT flags = 99;
    int hibernate = -1;
} fake;

DWORD GetLastError() { return fake.error; }
HANDLE GetCurrentProcess() { return 1; }
bool LookupPrivilegeValueW(const wchar_t*, const wchar_t* name, int* id) {
    CHECK(std::wstring(name) == L"SeShutdownPrivilege");
    *id = 7;
    return true;
}
bool OpenProcessToken(HANDLE, DWORD access, HANDLE* token) {
    CHECK(access == (TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY));
    ++fake.opens;
    *token = 2;
    return true;
}
void CloseHandle(HANDLE token) { CHECK(token == 2); ++fake.closes; }
bool AdjustTokenPrivileges(HANDLE token, bool all, TOKEN_PRIVILEGES* state, DWORD,
                           TOKEN_PRIVILEGES* old, DWORD*) {
    CHECK(token == 2 && !all && state->PrivilegeCount == 1 && state->Privileges[0].Luid == 7);
    if (old) {
        CHECK(state->Privileges[0].Attributes == SE_PRIVILEGE_ENABLED);
        if (!fake.assigned) {
            fake.error = ERROR_NOT_ALL_ASSIGNED;
            return true;
        }
        if (!fake.enabled) {
            *old = *state;
            old->Privileges[0].Attributes = 0;
        }
        fake.enabled = true;
    } else {
        CHECK(state->Privileges[0].Attributes == 0);
        ++fake.restores;
        fake.enabled = false;
    }
    fake.error = ERROR_SUCCESS;
    return true;
}
bool IsPwrHibernateAllowed() { return fake.available; }
bool IsPwrSuspendAllowed() { return fake.available; }
bool SetSuspendState(bool hibernate, bool force, bool disableWake) {
    CHECK(fake.enabled && !force && !disableWake);
    ++fake.requests;
    fake.hibernate = hibernate;
    fake.error = 5;
    return fake.accept;
}
bool ExitWindowsEx(UINT flags, DWORD) {
    CHECK(flags == EWX_LOGOFF || fake.enabled);
    ++fake.requests;
    fake.flags = flags;
    fake.error = 5;
    return fake.accept;
}
} // namespace

#define SST_FAKE_WIN32
#include "../src/power.cpp"

int main() {
    using sst::Action;
    using sst::request_power;
    CHECK(request_power(Action::Logoff).empty());
    CHECK(fake.flags == EWX_LOGOFF && fake.requests == 1 && fake.opens == 0);
    for (auto action : {Action::Hibernate, Action::Sleep}) {
        fake = {};
        fake.available = false;
        CHECK(!request_power(action).empty());
        CHECK(fake.requests == 0 && fake.opens == 0);
    }
    for (auto action : {Action::Shutdown, Action::Reboot, Action::Hibernate, Action::Sleep}) {
        fake = {};
        fake.assigned = false;
        CHECK(request_power(action).find(L"1300") != std::wstring::npos);
        CHECK(fake.requests == 0 && fake.closes == 1 && fake.restores == 0);
        for (bool accept : {false, true}) {
            fake = {};
            fake.accept = accept;
            const auto result = request_power(action);
            CHECK(accept ? result.empty() : result.find(L"5") != std::wstring::npos);
            CHECK(fake.requests == 1 && fake.closes == 1 && fake.restores == 1 && !fake.enabled);
            if (action == Action::Shutdown || action == Action::Reboot) {
                CHECK(fake.flags == (action == Action::Reboot ? EWX_REBOOT : EWX_POWEROFF));
            } else {
                CHECK(fake.hibernate == (action == Action::Hibernate));
            }
        }
    }
    fake = {};
    fake.enabled = true;
    CHECK(request_power(Action::Shutdown).empty());
    CHECK(fake.enabled && fake.restores == 0 && fake.closes == 1);
}
