#pragma once

#include <string>
#include <vector>

#include "nebula/sys/common.hpp"

namespace nebula {
namespace sys {
namespace process {

struct ProcessInfo {
    int pid = 0;
    int ppid = 0;
    std::string name;
    std::string state;
};

Status listProcesses(std::vector<ProcessInfo>& processes);
Status currentProcess(ProcessInfo& info);
Status spawn(const std::string& command);

} // namespace process
} // namespace sys
} // namespace nebula
