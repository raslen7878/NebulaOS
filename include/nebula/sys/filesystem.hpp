#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "nebula/sys/common.hpp"

namespace nebula {
namespace sys {
namespace filesystem {

struct FileInfo {
    std::string path;
    std::string name;
    bool is_directory = false;
    std::uintmax_t size = 0;
};

Status listDirectory(const std::string& path, std::vector<std::string>& entries);
Status readFile(const std::string& path, std::string& content);
Status stat(const std::string& path, FileInfo& info);
Status createDirectory(const std::string& path);

} // namespace filesystem
} // namespace sys
} // namespace nebula
