#pragma once

#include <string>
#include <vector>

#include "nebula/sys/common.hpp"

namespace nebula {
namespace sys {
namespace terminal {

struct CommandResult {
    Status status;
    std::vector<std::string> output;
};

Status dispatchCommand(const std::string& command, std::vector<std::string>& output);

} // namespace terminal
} // namespace sys
} // namespace nebula
