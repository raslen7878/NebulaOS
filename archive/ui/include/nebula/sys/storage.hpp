#pragma once

#include "nebula/sys/common.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace nebula {
namespace sys {
namespace storage {

struct StorageInfo {
    std::string path;
    std::string mount_point;
    std::string filesystem_type;
    std::uint64_t total_bytes = 0;
    std::uint64_t used_bytes = 0;
    std::uint64_t free_bytes = 0;
    std::uint64_t available_bytes = 0;
    bool supported = false;
};

struct StorageVolume {
    std::string name;
    std::string type;
    std::string mount_point;
    std::uint64_t total_bytes = 0;
    std::uint64_t used_bytes = 0;
    std::uint64_t free_bytes = 0;
    bool supported = false;
};

Status info(const std::string& path, StorageInfo& info);
Status listVolumes(std::vector<StorageVolume>& volumes);

} // namespace storage
} // namespace sys
} // namespace nebula
