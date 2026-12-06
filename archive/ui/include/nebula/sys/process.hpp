#pragma once

#include "nebula/sys/common.hpp"

#include <string>
#include <vector>

namespace nebula {
namespace sys {
namespace process {

struct ProcessInfo {
    std::uint32_t pid = 0;
    std::uint32_t ppid = 0;
    std::string name;
    std::string state;
};

Status listProcesses(std::vector<ProcessInfo>& processes);
Status currentProcess(ProcessInfo& info);
Status spawn(const std::string& command);

} // namespace process
} // namespace sys
} // namespace nebula
