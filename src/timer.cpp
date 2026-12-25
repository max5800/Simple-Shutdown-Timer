#include "timer.hpp"

#include <algorithm>
#include <limits>

namespace sst {
namespace {
constexpr std::uint32_t max_seconds = 99 * 3600 + 59 * 60 + 59;
constexpr std::uint64_t ms_per_second = 1000;

std::optional<std::uint32_t> parse_field(std::wstring_view text) {
    if (text.size() > 2) {
        return std::nullopt;
    }
    std::uint32_t value = 0;
    for (const wchar_t c : text) {
        if (c < L'0' || c > L'9') {
            return std::nullopt;
        }
        value = value * 10 + static_cast<std::uint32_t>(c - L'0');
    }
    return value;
}
} // namespace

std::optional<std::uint32_t> parse_duration(std::wstring_view hours,
                                            std::wstring_view minutes,
                                            std::wstring_view seconds) {
    const auto h = parse_field(hours);
    const auto m = parse_field(minutes);
    const auto s = parse_field(seconds);
    if (!h || !m || !s || *m > 59 || *s > 59) {
        return std::nullopt;
    }
    const auto total = *h * 3600 + *m * 60 + *s;
    if (total == 0) {
        return std::nullopt;
    }
    return total;
}

std::optional<Request> parse_argument(std::wstring_view arg) {
    if (arg == L"/sleepnow") {
        return Request{Action::Sleep, 0};
    }
    if (arg.size() != 8 || arg[2] != L':' || arg[5] != L':') {
        return std::nullopt;
    }
    const auto duration = parse_duration(arg.substr(0, 2), arg.substr(3, 2), arg.substr(6));
    if (!duration) {
        return std::nullopt;
    }
    return Request{Action::Shutdown, *duration};
}

bool Timer::start(Request request, std::uint64_t now_ms) {
    constexpr auto limit = (std::numeric_limits<std::uint64_t>::max)();
    if (running() || request.seconds == 0 || request.seconds > max_seconds ||
        generation_ == limit) {
        return false;
    }
    const auto duration_ms = request.seconds * ms_per_second;
    if (now_ms > limit - duration_ms) {
        return false;
    }
    ++generation_;
    duration_seconds_ = request.seconds;
    deadline_ms_ = now_ms + duration_ms;
    pending_ = request.action;
    return true;
}

bool Timer::stop() {
    if (!running()) {
        return false;
    }
    pending_.reset();
    return true;
}

bool Timer::running() const {
    return pending_.has_value();
}

std::uint64_t Timer::generation() const {
    return generation_;
}

std::uint32_t Timer::remaining(std::uint64_t now_ms) const {
    if (!running() || now_ms >= deadline_ms_) {
        return 0;
    }
    const auto delta = deadline_ms_ - now_ms;
    // Start rounds up; an immediate sample can still be one millisecond earlier.
    const auto left = 1 + (delta - 1) / ms_per_second;
    return static_cast<std::uint32_t>(std::min<std::uint64_t>(duration_seconds_, left));
}

std::optional<Action> Timer::expire(std::uint64_t observed_generation, std::uint64_t now_ms) {
    if (!running() || observed_generation != generation_ || now_ms < deadline_ms_) {
        return std::nullopt;
    }
    const auto action = pending_;
    pending_.reset();
    return action;
}

} // namespace sst
