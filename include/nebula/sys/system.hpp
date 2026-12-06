#pragma once

#include <string>

#include "nebula/sys/common.hpp"

namespace nebula {
namespace sys {
namespace system {

struct SystemInfo {
    std::string os_name = "NebulaOS";
    std::string kernel_name = "NebulaOS";
    std::string architecture = "x86_64";
    std::string hostname = "nebula-host";
    bool host_mode = true;
};

Status info(SystemInfo& info);
Status uname(std::string& output);

} // namespace system
} // namespace sys
} // namespace nebula
