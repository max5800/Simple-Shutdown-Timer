#include "timer.hpp"

#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

namespace {
using namespace sst;

// Stay active in release builds too.
void check(bool passed, const char* expression, int line) {
    if (!passed) {
        std::cerr << "timer_tests:" << line << ": " << expression << " failed\n";
        std::exit(EXIT_FAILURE);
    }
}
#define CHECK(expression) check((expression), #expression, __LINE__)

struct Recorder {
    std::vector<Action> actions;

    void tick(Timer& timer, std::uint64_t generation, std::uint64_t now_ms) {
        if (const auto action = timer.expire(generation, now_ms)) {
            CHECK(!timer.running());
            actions.push_back(*action);
        }
    }
};

void duration_fields() {
    CHECK(parse_duration(L"", L"45", L"") == 2700u);
    CHECK(parse_duration(L"1", L"2", L"3") == 3723u);
    CHECK(parse_duration(L"", L"", L"01") == 1u);
    CHECK(parse_duration(L"99", L"59", L"59") == 359999u);
    CHECK(!parse_duration(L"", L"", L""));
    CHECK(!parse_duration(L"00", L"0", L""));
    CHECK(!parse_duration(L"100", L"", L""));
    CHECK(!parse_duration(L"1", L"60", L""));
    CHECK(!parse_duration(L"1", L"", L"60"));
    for (const auto invalid : {L"-1", L"+1", L" 1", L"1 ", L"1.", L"a", L"\uff11", L"4294967297"}) {
        CHECK(!parse_duration(invalid, L"1", L"1"));
        CHECK(!parse_duration(L"1", invalid, L"1"));
        CHECK(!parse_duration(L"1", L"1", invalid));
    }
}

void command_line() {
    for (const auto invalid : {L"", L"00:00:00", L"0:00:01", L"00:0:01", L"00:00:1",
                               L"00:00:01 ", L" 0:00:01", L"00-00:01", L"00:00-01",
                               L"00:60:00", L"00:00:60", L"100:00:00", L"00:0x:01",
                               L"/SLEEPNOW", L"/sleepnow ", L"/sleep", L"-sleepnow"}) {
        CHECK(!parse_argument(invalid));
    }
    CHECK(!parse_argument(std::wstring_view(L"00:00:01\0", 9)));
    const auto shutdown = parse_argument(L"02:30:00");
    CHECK(shutdown && shutdown->action == Action::Shutdown && shutdown->seconds == 9000);
    const auto sleep = parse_argument(L"/sleepnow");
    CHECK(sleep && sleep->action == Action::Sleep && sleep->seconds == 0);
    Timer timer;
    CHECK(!timer.start(*sleep, 0));
    CHECK(!timer.running());
}

void checked_deadline() {
    constexpr auto limit = std::numeric_limits<std::uint64_t>::max();
    Timer timer;
    CHECK(!timer.running());
    CHECK(!timer.stop());
    CHECK(timer.remaining(0) == 0);
    CHECK(!timer.expire(timer.generation(), 0));
    CHECK(!timer.start({Action::Shutdown, 0}, 0));
    CHECK(!timer.start({Action::Shutdown, 360000}, 0));
    CHECK(!timer.start({Action::Shutdown, 1}, limit - 999));
    CHECK(!timer.running());
    CHECK(timer.start({Action::Shutdown, 1}, limit - 1000));
    CHECK(timer.remaining(limit - 1) == 1u);
    CHECK(!timer.expire(timer.generation(), limit - 1));
    CHECK(timer.expire(timer.generation(), limit) == Action::Shutdown);
}

void immediate_stop() {
    // In one fractional millisecond, start rounds up and the next sample down.
    Timer timer;
    for (const auto seconds : {1u, 359999u}) {
        CHECK(timer.start({Action::Shutdown, seconds}, 2));
        CHECK(timer.remaining(1) == seconds);
        CHECK(!timer.expire(timer.generation(), 1));
        CHECK(timer.stop());
        CHECK(timer.remaining(1) == 0);
    }
}

void one_shot() {
    Timer timer;
    Recorder recorder;
    constexpr std::uint64_t start = 123;
    constexpr auto deadline = start + 359999000;
    CHECK(timer.start({Action::Hibernate, 359999}, start));
    const auto id = timer.generation();
    CHECK(timer.running());
    CHECK(!timer.start({Action::Reboot, 1}, start + 1));
    CHECK(timer.generation() == id);
    CHECK(timer.remaining(start) == 359999u);
    CHECK(timer.remaining(start + 999) == 359999u);
    CHECK(timer.remaining(start + 1000) == 359998);
    CHECK(timer.remaining(deadline - 1) == 1u);
    recorder.tick(timer, id, deadline - 1);
    CHECK(recorder.actions.empty());
    CHECK(timer.remaining(deadline) == 0);
    CHECK(timer.running());
    recorder.tick(timer, id, deadline);
    CHECK(!timer.stop());
    recorder.tick(timer, id, deadline);
    recorder.tick(timer, id, deadline + 5000);
    CHECK(!timer.stop());
    CHECK(recorder.actions == std::vector<Action>{Action::Hibernate});
}

void cancellation_and_restart() {
    Timer timer;
    Recorder recorder;
    CHECK(timer.start({Action::Logoff, 1}, 0));
    const auto first = timer.generation();
    CHECK(timer.remaining(999) == 1u);
    CHECK(timer.stop());
    CHECK(!timer.stop());
    CHECK(timer.remaining(999) == 0);
    CHECK(timer.start({Action::Reboot, 2}, 999));
    const auto second = timer.generation();
    CHECK(first != second);
    recorder.tick(timer, first, 1000);
    recorder.tick(timer, second, 2998);
    recorder.tick(timer, first, 2999);
    CHECK(recorder.actions.empty());
    CHECK(timer.running());
    recorder.tick(timer, second, 2999);
    CHECK(recorder.actions == std::vector<Action>{Action::Reboot});

    std::uint64_t now = 4000;
    for (const auto action : {Action::Logoff, Action::Sleep, Action::Shutdown}) {
        CHECK(timer.start({action, 1}, now));
        now += 5000; // No notifications until well past the deadline.
        const auto count = recorder.actions.size();
        recorder.tick(timer, timer.generation(), now);
        recorder.tick(timer, timer.generation(), now);
        CHECK(recorder.actions.size() == count + 1);
        CHECK(recorder.actions.back() == action);
    }
}
} // namespace

int main() {
    duration_fields();
    command_line();
    checked_deadline();
    immediate_stop();
    one_shot();
    cancellation_and_restart();
    std::cout << "Timer tests passed\n";
}
