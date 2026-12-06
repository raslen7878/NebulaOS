#pragma once

#include "nebula/sys/common.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace nebula {
namespace sys {
namespace filesystem {

struct FileInfo {
    std::string path;
    std::string name;
    bool is_directory = false;
    std::uint64_t size = 0;
};

Status listDirectory(const std::string& path, std::vector<std::string>& entries);
Status readFile(const std::string& path, std::string& content);
Status stat(const std::string& path, FileInfo& info);
Status createDirectory(const std::string& path);
Status createFile(const std::string& path);
Status remove(const std::string& path);
Status move(const std::string& source, const std::string& destination);
Status copy(const std::string& source, const std::string& destination);
Status currentDirectory(std::string& path);
Status changeDirectory(const std::string& path);
Status writeFile(const std::string& path, const std::string& content);
Status rename(const std::string& oldPath, const std::string& newPath);
Status deleteFile(const std::string& path);

} // namespace filesystem
} // namespace sys
} // namespace nebula
