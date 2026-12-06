#pragma once

#include "nebula/sys/common.hpp"

#include <string>
#include <vector>

namespace nebula {
namespace sys {
namespace terminal {

Status dispatchCommand(const std::string& command, std::vector<std::string>& output);

} // namespace terminal
} // namespace sys
} // namespace nebula
