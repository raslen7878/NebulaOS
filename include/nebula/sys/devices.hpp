#pragma once

#include <string>
#include <vector>

#include "nebula/sys/common.hpp"

namespace nebula {
namespace sys {
namespace devices {

struct DeviceInfo {
    std::string name;
    std::string type;
    std::string path;
    bool present = false;
};

Status listDevices(std::vector<DeviceInfo>& devices);

} // namespace devices
} // namespace sys
} // namespace nebula
