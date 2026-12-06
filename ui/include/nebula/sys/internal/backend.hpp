#pragma once

#include "nebula/sys/common.hpp"
#include "nebula/sys/devices.hpp"
#include "nebula/sys/filesystem.hpp"
#include "nebula/sys/input.hpp"
#include "nebula/sys/memory.hpp"
#include "nebula/sys/process.hpp"
#include "nebula/sys/storage.hpp"
#include "nebula/sys/system.hpp"
#include "nebula/sys/terminal.hpp"
#include "nebula/sys/time.hpp"

#include <string>
#include <vector>

namespace nebula {
namespace sys {
namespace internal {

class SystemBackend {
public:
    virtual ~SystemBackend() = default;

    virtual Status listDirectory(const std::string& path, std::vector<std::string>& entries) = 0;
    virtual Status readFile(const std::string& path, std::string& content) = 0;
    virtual Status stat(const std::string& path, filesystem::FileInfo& info) = 0;
    virtual Status createDirectory(const std::string& path) = 0;
    virtual Status createFile(const std::string& path) = 0;
    virtual Status remove(const std::string& path) = 0;
    virtual Status move(const std::string& source, const std::string& destination) = 0;
    virtual Status copy(const std::string& source, const std::string& destination) = 0;
    virtual Status currentDirectory(std::string& path) = 0;
    virtual Status changeDirectory(const std::string& path) = 0;
    virtual Status rename(const std::string& oldPath, const std::string& newPath) = 0;
    virtual Status deleteFile(const std::string& path) = 0;
    virtual Status writeFile(const std::string& path, const std::string& content) = 0;

    virtual Status listProcesses(std::vector<process::ProcessInfo>& processes) = 0;
    virtual Status currentProcess(process::ProcessInfo& info) = 0;
    virtual Status spawn(const std::string& command) = 0;

    virtual Status systemInfo(system::SystemInfo& info) = 0;
    virtual Status uname(std::string& output) = 0;

    virtual Status memoryInfo(memory::MemoryInfo& info) = 0;
    virtual Status now(time::TimeInfo& info) = 0;
    virtual Status inputState(input::InputState& state) = 0;
    virtual Status dispatchCommand(const std::string& command, std::vector<std::string>& output) = 0;
    virtual Status listDevices(std::vector<devices::DeviceInfo>& devices) = 0;
    virtual Status storageInfo(const std::string& path, storage::StorageInfo& info) = 0;
    virtual Status listVolumes(std::vector<storage::StorageVolume>& volumes) = 0;
};

class HostBackend final : public SystemBackend {
public:
    Status listDirectory(const std::string& path, std::vector<std::string>& entries) override;
    Status readFile(const std::string& path, std::string& content) override;
    Status stat(const std::string& path, filesystem::FileInfo& info) override;
    Status createDirectory(const std::string& path) override;
    Status createFile(const std::string& path) override;
    Status remove(const std::string& path) override;
    Status move(const std::string& source, const std::string& destination) override;
    Status copy(const std::string& source, const std::string& destination) override;
    Status currentDirectory(std::string& path) override;
    Status changeDirectory(const std::string& path) override;
    Status rename(const std::string& oldPath, const std::string& newPath) override;
    Status deleteFile(const std::string& path) override;
    Status writeFile(const std::string& path, const std::string& content) override;

    Status listProcesses(std::vector<process::ProcessInfo>& processes) override;
    Status currentProcess(process::ProcessInfo& info) override;
    Status spawn(const std::string& command) override;

    Status systemInfo(system::SystemInfo& info) override;
    Status uname(std::string& output) override;

    Status memoryInfo(memory::MemoryInfo& info) override;
    Status now(time::TimeInfo& info) override;
    Status inputState(input::InputState& state) override;
    Status dispatchCommand(const std::string& command, std::vector<std::string>& output) override;
    Status listDevices(std::vector<devices::DeviceInfo>& devices) override;
    Status storageInfo(const std::string& path, storage::StorageInfo& info) override;
    Status listVolumes(std::vector<storage::StorageVolume>& volumes) override;
};

class NebulaOSBackend final : public SystemBackend {
public:
    Status listDirectory(const std::string& path, std::vector<std::string>& entries) override;
    Status readFile(const std::string& path, std::string& content) override;
    Status stat(const std::string& path, filesystem::FileInfo& info) override;
    Status createDirectory(const std::string& path) override;
    Status createFile(const std::string& path) override;
    Status remove(const std::string& path) override;
    Status move(const std::string& source, const std::string& destination) override;
    Status copy(const std::string& source, const std::string& destination) override;
    Status currentDirectory(std::string& path) override;
    Status changeDirectory(const std::string& path) override;
    Status rename(const std::string& oldPath, const std::string& newPath) override;
    Status deleteFile(const std::string& path) override;
    Status writeFile(const std::string& path, const std::string& content) override;

    Status listProcesses(std::vector<process::ProcessInfo>& processes) override;
    Status currentProcess(process::ProcessInfo& info) override;
    Status spawn(const std::string& command) override;

    Status systemInfo(system::SystemInfo& info) override;
    Status uname(std::string& output) override;

    Status memoryInfo(memory::MemoryInfo& info) override;
    Status now(time::TimeInfo& info) override;
    Status inputState(input::InputState& state) override;
    Status dispatchCommand(const std::string& command, std::vector<std::string>& output) override;
    Status listDevices(std::vector<devices::DeviceInfo>& devices) override;
    Status storageInfo(const std::string& path, storage::StorageInfo& info) override;
    Status listVolumes(std::vector<storage::StorageVolume>& volumes) override;
};

SystemBackend& backend();

} // namespace internal
} // namespace sys
} // namespace nebula
