#include "nebula/sys/common.hpp"
#include "nebula/sys/devices.hpp"
#include "nebula/sys/filesystem.hpp"
#include "nebula/sys/input.hpp"
#include "nebula/sys/internal/backend.hpp"
#include "nebula/sys/memory.hpp"
#include "nebula/sys/process.hpp"
#include "nebula/sys/storage.hpp"
#include "nebula/sys/system.hpp"
#include "nebula/sys/terminal.hpp"
#include "nebula/sys/time.hpp"

namespace nebula {
namespace sys {

namespace filesystem {

Status listDirectory(const std::string& path, std::vector<std::string>& entries)
{
    return internal::backend().listDirectory(path, entries);
}

Status readFile(const std::string& path, std::string& content)
{
    return internal::backend().readFile(path, content);
}

Status stat(const std::string& path, FileInfo& info)
{
    return internal::backend().stat(path, info);
}

Status createDirectory(const std::string& path)
{
    return internal::backend().createDirectory(path);
}

Status createFile(const std::string& path)
{
    return internal::backend().createFile(path);
}

Status remove(const std::string& path)
{
    return internal::backend().remove(path);
}

Status move(const std::string& source, const std::string& destination)
{
    return internal::backend().move(source, destination);
}

Status copy(const std::string& source, const std::string& destination)
{
    return internal::backend().copy(source, destination);
}

Status currentDirectory(std::string& path)
{
    return internal::backend().currentDirectory(path);
}

Status changeDirectory(const std::string& path)
{
    return internal::backend().changeDirectory(path);
}

Status writeFile(const std::string& path, const std::string& content)
{
    return internal::backend().writeFile(path, content);
}

Status rename(const std::string& oldPath, const std::string& newPath)
{
    return internal::backend().rename(oldPath, newPath);
}

Status deleteFile(const std::string& path)
{
    return internal::backend().deleteFile(path);
}

} // namespace filesystem

namespace process {

Status listProcesses(std::vector<ProcessInfo>& processes)
{
    return internal::backend().listProcesses(processes);
}

Status currentProcess(ProcessInfo& info)
{
    return internal::backend().currentProcess(info);
}

Status spawn(const std::string& command)
{
    return internal::backend().spawn(command);
}

} // namespace process

namespace system {

Status info(SystemInfo& info)
{
    return internal::backend().systemInfo(info);
}

Status uname(std::string& output)
{
    return internal::backend().uname(output);
}

} // namespace system

namespace memory {

Status info(MemoryInfo& info)
{
    return internal::backend().memoryInfo(info);
}

} // namespace memory

namespace time {

Status now(TimeInfo& info)
{
    return internal::backend().now(info);
}

} // namespace time

namespace input {

Status state(InputState& state)
{
    return internal::backend().inputState(state);
}

} // namespace input

namespace terminal {

Status dispatchCommand(const std::string& command, std::vector<std::string>& output)
{
    return internal::backend().dispatchCommand(command, output);
}

} // namespace terminal

namespace devices {

Status listDevices(std::vector<DeviceInfo>& devices)
{
    return internal::backend().listDevices(devices);
}

} // namespace devices

namespace storage {

Status info(const std::string& path, StorageInfo& info)
{
    return internal::backend().storageInfo(path, info);
}

Status listVolumes(std::vector<StorageVolume>& volumes)
{
    return internal::backend().listVolumes(volumes);
}

} // namespace storage

} // namespace sys
} // namespace nebula
