#pragma once

#include "nebula/sys/common.hpp"

#include <cstdint>

namespace nebula {
namespace sys {
namespace memory {

struct MemoryInfo {
    std::uint64_t total_bytes = 0;
    std::uint64_t used_bytes = 0;
    std::uint64_t free_bytes = 0;
    std::uint64_t available_bytes = 0;
};

Status info(MemoryInfo& info);

} // namespace memory
} // namespace sys
} // namespace nebula
