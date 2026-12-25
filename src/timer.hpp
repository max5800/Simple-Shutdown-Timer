#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace sst {

enum class Action { Logoff, Reboot, Shutdown, Hibernate, Sleep };

struct Request {
    Action action;
    std::uint32_t seconds;
};

// Dialog fields contain zero to two ASCII digits. Empty fields count as zero.
std::optional<std::uint32_t> parse_duration(std::wstring_view hours,
                                            std::wstring_view minutes,
                                            std::wstring_view seconds);
std::optional<Request> parse_argument(std::wstring_view arg);

// Call serially using a single monotonic millisecond clock. Capture generation()
// after start and pass that identity back when delivering a notification.
class Timer {
public:
    bool start(Request request, std::uint64_t now_ms);
    bool stop();
    bool running() const;
    std::uint64_t generation() const;
    std::uint32_t remaining(std::uint64_t now_ms) const;
    std::optional<Action> expire(std::uint64_t observed_generation, std::uint64_t now_ms);

private:
    std::optional<Action> pending_;
    std::uint32_t duration_seconds_ = 0;
    std::uint64_t deadline_ms_ = 0;
    std::uint64_t generation_ = 0;
};

} // namespace sst
