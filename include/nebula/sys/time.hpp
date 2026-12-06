#pragma once

#include <cstdint>

#include "nebula/sys/common.hpp"

namespace nebula {
namespace sys {
namespace time {

struct TimeInfo {
    std::uint64_t seconds = 0;
    std::uint64_t milliseconds = 0;
};

Status now(TimeInfo& info);

} // namespace time
} // namespace sys
} // namespace nebula
