#pragma once

#include "nebula/sys/common.hpp"

#include <string>

namespace nebula {
namespace sys {
namespace system {

struct SystemInfo {
    std::string os_name;
    std::string kernel_name;
    std::string architecture;
    std::string hostname;
    bool host_mode = false;
};

Status info(SystemInfo& info);
Status uname(std::string& output);

} // namespace system
} // namespace sys
} // namespace nebula
