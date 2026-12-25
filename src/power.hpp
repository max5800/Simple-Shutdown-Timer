#pragma once

#include "timer.hpp"

#include <string>

namespace sst {

// Empty means Windows accepted the request, not that the transition completed.
[[nodiscard]] std::wstring request_power(Action action);

} // namespace sst
