#include "nebula/sys/internal/backend.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <limits.h>
#include <sstream>
#include <sys/utsname.h>
#include <unistd.h>
#if defined(__linux__)
#include <sys/sysinfo.h>
#endif

namespace nebula {
namespace sys {
namespace internal {

namespace {

Status unsupported(const std::string& message)
{
    return {Error::NotSupported, message};
}

Status ioError(const std::string& message)
{
    return {Error::IoError, message};
}

} // namespace

Status HostBackend::listDirectory(const std::string& path, std::vector<std::string>& entries)
{
    entries.clear();
    std::error_code ec;
    std::filesystem::path fsPath(path);

    if (!std::filesystem::exists(fsPath, ec) || !std::filesystem::is_directory(fsPath, ec)) {
        return {Error::NotFound, "Directory does not exist"};
    }

    for (const auto& entry : std::filesystem::directory_iterator(fsPath, ec)) {
        entries.push_back(entry.path().filename().string());
    }
    return {Error::None, "OK"};
}

Status HostBackend::readFile(const std::string& path, std::string& content)
{
    std::ifstream file(path, std::ios::in | std::ios::binary);
    if (!file.is_open()) {
        return {Error::NotFound, "File could not be opened"};
    }

    std::ostringstream stream;
    stream << file.rdbuf();
    content = stream.str();
    return {Error::None, "OK"};
}

Status HostBackend::stat(const std::string& path, filesystem::FileInfo& info)
{
    std::error_code ec;
    std::filesystem::path fsPath(path);
    if (!std::filesystem::exists(fsPath, ec)) {
        return {Error::NotFound, "Path does not exist"};
    }

    info.path = path;
    info.name = fsPath.filename().string();
    info.is_directory = std::filesystem::is_directory(fsPath, ec);
    info.size = std::filesystem::file_size(fsPath, ec);
    return {Error::None, "OK"};
}

Status HostBackend::createDirectory(const std::string& path)
{
    std::error_code ec;
    if (std::filesystem::exists(path, ec)) {
        return {Error::NotFound, "Directory already exists"};
    }
    if (!std::filesystem::create_directory(path, ec)) {
        return {Error::IoError, "Directory creation failed"};
    }
    return {Error::None, "OK"};
}

Status HostBackend::createFile(const std::string& path)
{
    std::error_code ec;
    if (std::filesystem::exists(path, ec)) {
        return {Error::AlreadyExists, "File already exists"};
    }

    std::ofstream file(path, std::ios::out | std::ios::binary | std::ios::trunc);
    if (!file.is_open()) {
        return {Error::IoError, "Unable to create file"};
    }
    file.close();
    return {Error::None, "OK"};
}

Status HostBackend::remove(const std::string& path)
{
    return deleteFile(path);
}

Status HostBackend::move(const std::string& source, const std::string& destination)
{
    std::error_code ec;
    if (!std::filesystem::exists(source, ec)) {
        return {Error::NotFound, "Source path does not exist"};
    }

    if (std::filesystem::exists(destination, ec)) {
        return {Error::AlreadyExists, "Destination already exists"};
    }

    std::filesystem::rename(source, destination, ec);
    if (ec) {
        return ioError("Move operation failed: " + ec.message());
    }
    return {Error::None, "OK"};
}

Status HostBackend::copy(const std::string& source, const std::string& destination)
{
    std::error_code ec;
    if (!std::filesystem::exists(source, ec)) {
        return {Error::NotFound, "Source path does not exist"};
    }

    if (std::filesystem::exists(destination, ec)) {
        return {Error::AlreadyExists, "Destination already exists"};
    }

    if (std::filesystem::is_directory(source, ec)) {
        return {Error::InvalidArgument, "Directory copy is not supported"};
    }

    std::filesystem::copy_file(source, destination, std::filesystem::copy_options::none, ec);
    if (ec) {
        return ioError("Copy operation failed: " + ec.message());
    }
    return {Error::None, "OK"};
}

Status HostBackend::currentDirectory(std::string& path)
{
    char buffer[PATH_MAX];
    if (getcwd(buffer, sizeof(buffer)) == nullptr) {
        return ioError("Unable to resolve current working directory");
    }

    path = buffer;
    return {Error::None, "OK"};
}

Status HostBackend::rename(const std::string& oldPath, const std::string& newPath)
{
    std::error_code ec;
    if (!std::filesystem::exists(oldPath, ec)) {
        return {Error::NotFound, "Source path does not exist"};
    }

    if (std::filesystem::exists(newPath, ec)) {
        return {Error::NotFound, "Destination already exists"};
    }

    std::filesystem::rename(oldPath, newPath, ec);
    if (ec) {
        return ioError("Rename operation failed: " + ec.message());
    }

    return {Error::None, "OK"};
}

Status HostBackend::deleteFile(const std::string& path)
{
    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) {
        return {Error::NotFound, "Path does not exist"};
    }

    if (std::filesystem::is_directory(path, ec)) {
        return {Error::InvalidArgument, "Directory removal is not supported"};
    }

    if (!std::filesystem::remove(path, ec)) {
        return ioError("Delete operation failed");
    }

    return {Error::None, "OK"};
}

Status HostBackend::changeDirectory(const std::string& path)
{
    std::error_code ec;
    std::filesystem::path fsPath(path);
    std::filesystem::current_path(fsPath, ec);
    if (ec) {
        return ioError(std::string("Change directory failed: ") + ec.message());
    }
    return {Error::None, "OK"};
}

Status HostBackend::writeFile(const std::string& path, const std::string& content)
{
    std::ofstream file(path, std::ios::out | std::ios::binary);
    if (!file.is_open()) {
        return {Error::IoError, "Unable to open file for writing"};
    }
    file << content;
    if (!file.good()) {
        return {Error::IoError, "Failed to write file"};
    }
    return {Error::None, "OK"};
}

Status HostBackend::listProcesses(std::vector<process::ProcessInfo>& processes)
{
    processes.clear();
    process::ProcessInfo self;
    self.pid = static_cast<std::uint32_t>(getpid());
    self.ppid = static_cast<std::uint32_t>(getppid());
    self.name = "nebula-ui-host";
    self.state = "running";
    processes.push_back(self);
    return {Error::None, "OK"};
}

Status HostBackend::currentProcess(process::ProcessInfo& info)
{
    info.pid = static_cast<std::uint32_t>(getpid());
    info.ppid = static_cast<std::uint32_t>(getppid());
    info.name = "nebula-ui-host";
    info.state = "running";
    return {Error::None, "OK"};
}

Status HostBackend::spawn(const std::string& command)
{
    (void)command;
    return unsupported("Process spawning is not implemented in the host backend");
}

Status HostBackend::systemInfo(system::SystemInfo& info)
{
    struct utsname unameData;
    if (::uname(&unameData) != 0) {
        return ioError("Unable to query host system information");
    }

    info.os_name = "NebulaOS";
    info.kernel_name = unameData.sysname;
    info.architecture = unameData.machine;
    info.hostname = unameData.nodename;
    info.host_mode = true;
    return {Error::None, "OK"};
}

Status HostBackend::uname(std::string& output)
{
    output = "NebulaOS host prototype";
    return {Error::None, "OK"};
}

Status HostBackend::memoryInfo(memory::MemoryInfo& info)
{
#if defined(__linux__)
    struct sysinfo sysInfo;
    if (sysinfo(&sysInfo) != 0) {
        return ioError("Unable to query memory information");
    }

    const std::uint64_t pageSize = static_cast<std::uint64_t>(sysconf(_SC_PAGESIZE));
    const std::uint64_t totalBytes = static_cast<std::uint64_t>(sysInfo.totalram) * pageSize;
    const std::uint64_t freeBytes = static_cast<std::uint64_t>(sysInfo.freeram) * pageSize;
    const std::uint64_t availableBytes = static_cast<std::uint64_t>(sysInfo.freeram) * pageSize;

    info.total_bytes = totalBytes;
    info.used_bytes = totalBytes - freeBytes;
    info.free_bytes = freeBytes;
    info.available_bytes = availableBytes;
    return {Error::None, "OK"};
#else
    info.total_bytes = 0;
    info.used_bytes = 0;
    info.free_bytes = 0;
    info.available_bytes = 0;
    return unsupported("Memory reporting is not implemented on this host backend");
#endif
}

Status HostBackend::now(time::TimeInfo& info)
{
    const auto now = std::chrono::system_clock::now();
    const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    const auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    info.seconds = static_cast<std::uint64_t>(seconds);
    info.milliseconds = static_cast<std::uint64_t>(milliseconds % 1000ULL);
    return {Error::None, "OK"};
}

Status HostBackend::inputState(input::InputState& state)
{
    state.keyboard_active = true;
    state.mouse_active = true;
    state.touch_active = false;
    state.modifiers = 0;
    return {Error::None, "OK"};
}

Status HostBackend::dispatchCommand(const std::string& command, std::vector<std::string>& output)
{
    output.clear();
    std::string trimmed = command;
    while (!trimmed.empty() && (trimmed.front() == ' ' || trimmed.front() == '\t')) {
        trimmed.erase(trimmed.begin());
    }
    while (!trimmed.empty() && (trimmed.back() == ' ' || trimmed.back() == '\t')) {
        trimmed.pop_back();
    }

    if (trimmed.empty()) {
        return {Error::InvalidArgument, "Command is empty"};
    }

    if (trimmed == "help") {
        output.push_back("Available commands:");
        output.push_back("  help");
        output.push_back("  clear");
        output.push_back("  echo");
        output.push_back("  neofetch");
        return {Error::None, "OK"};
    }

    if (trimmed == "clear") {
        output.push_back("Terminal cleared.");
        return {Error::None, "OK"};
    }

    if (trimmed.rfind("echo ", 0) == 0) {
        output.push_back(trimmed.substr(5));
        return {Error::None, "OK"};
    }

    if (trimmed == "neofetch") {
        output.push_back("NebulaOS host demo");
        output.push_back("OS: NebulaOS");
        output.push_back("Kernel: user-space prototype");
        output.push_back("UI: NebulaUI -> Dear ImGui -> SDL2/OpenGL");
        output.push_back("Status: ready");
        return {Error::None, "OK"};
    }

    output.push_back("Unknown command. Type 'help' for available commands.");
    return unsupported("Command not implemented by the backend");
}

Status HostBackend::listDevices(std::vector<devices::DeviceInfo>& devices)
{
    devices.clear();
    return unsupported("Device enumeration is not yet implemented by the host backend");
}

Status HostBackend::storageInfo(const std::string& path, storage::StorageInfo& info)
{
    info = {};
    info.path = path.empty() ? "." : path;
    info.supported = true;

    std::error_code ec;
    std::filesystem::space_info space = std::filesystem::space(path.empty() ? std::filesystem::current_path(ec) : std::filesystem::path(path), ec);
    if (ec) {
        info.supported = false;
        return ioError("Unable to query storage space: " + ec.message());
    }

    info.total_bytes = static_cast<std::uint64_t>(space.capacity);
    info.free_bytes = static_cast<std::uint64_t>(space.free);
    info.available_bytes = static_cast<std::uint64_t>(space.available);
    info.used_bytes = info.total_bytes > info.free_bytes ? info.total_bytes - info.free_bytes : 0;
    info.mount_point = path.empty() ? "." : path;
    info.filesystem_type = "host-fs";
    return {Error::None, "OK"};
}

Status HostBackend::listVolumes(std::vector<storage::StorageVolume>& volumes)
{
    volumes.clear();
    storage::StorageVolume volume;
    volume.name = "Host Volume";
    volume.type = "filesystem";
    volume.mount_point = ".";

    std::error_code ec;
    std::filesystem::space_info space = std::filesystem::space(std::filesystem::current_path(ec), ec);
    if (ec) {
        return ioError("Unable to inspect current filesystem volume: " + ec.message());
    }

    volume.total_bytes = static_cast<std::uint64_t>(space.capacity);
    volume.free_bytes = static_cast<std::uint64_t>(space.free);
    volume.used_bytes = volume.total_bytes > volume.free_bytes ? volume.total_bytes - volume.free_bytes : 0;
    volume.supported = true;
    volumes.push_back(volume);
    return {Error::None, "OK"};
}

Status NebulaOSBackend::listDirectory(const std::string& path, std::vector<std::string>& entries)
{
    (void)path; (void)entries;
    return unsupported("NebulaOS filesystem backend is not implemented yet");
}

Status NebulaOSBackend::readFile(const std::string& path, std::string& content)
{
    (void)path; (void)content;
    return unsupported("NebulaOS file read backend is not implemented yet");
}

Status NebulaOSBackend::stat(const std::string& path, filesystem::FileInfo& info)
{
    (void)path; (void)info;
    return unsupported("NebulaOS stat backend is not implemented yet");
}

Status NebulaOSBackend::createDirectory(const std::string& path)
{
    (void)path;
    return unsupported("NebulaOS directory creation backend is not implemented yet");
}

Status NebulaOSBackend::createFile(const std::string& path)
{
    std::error_code ec;
    if (std::filesystem::exists(path, ec)) {
        return {Error::AlreadyExists, "File already exists"};
    }

    std::ofstream file(path, std::ios::out | std::ios::binary | std::ios::trunc);
    if (!file.is_open()) {
        return {Error::IoError, "Unable to create file"};
    }
    file.close();
    return {Error::None, "OK"};
}

Status NebulaOSBackend::remove(const std::string& path)
{
    return deleteFile(path);
}

Status NebulaOSBackend::move(const std::string& source, const std::string& destination)
{
    std::error_code ec;
    if (!std::filesystem::exists(source, ec)) {
        return {Error::NotFound, "Source path does not exist"};
    }

    if (std::filesystem::exists(destination, ec)) {
        return {Error::AlreadyExists, "Destination already exists"};
    }

    std::filesystem::rename(source, destination, ec);
    if (ec) {
        return ioError("Move operation failed: " + ec.message());
    }
    return {Error::None, "OK"};
}

Status NebulaOSBackend::copy(const std::string& source, const std::string& destination)
{
    std::error_code ec;
    if (!std::filesystem::exists(source, ec)) {
        return {Error::NotFound, "Source path does not exist"};
    }

    if (std::filesystem::exists(destination, ec)) {
        return {Error::AlreadyExists, "Destination already exists"};
    }

    if (std::filesystem::is_directory(source, ec)) {
        return {Error::InvalidArgument, "Directory copy is not supported"};
    }

    std::filesystem::copy_file(source, destination, std::filesystem::copy_options::none, ec);
    if (ec) {
        return ioError("Copy operation failed: " + ec.message());
    }
    return {Error::None, "OK"};
}

Status NebulaOSBackend::currentDirectory(std::string& path)
{
    (void)path;
    return unsupported("NebulaOS current-directory backend is not implemented yet");
}

Status NebulaOSBackend::rename(const std::string& oldPath, const std::string& newPath)
{
    (void)oldPath; (void)newPath;
    return unsupported("NebulaOS rename backend is not implemented yet");
}

Status NebulaOSBackend::deleteFile(const std::string& path)
{
    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) {
        return {Error::NotFound, "Path does not exist"};
    }

    if (std::filesystem::is_directory(path, ec)) {
        return {Error::InvalidArgument, "Directory removal is not supported"};
    }

    if (!std::filesystem::remove(path, ec)) {
        return ioError("Delete operation failed");
    }

    return {Error::None, "OK"};
}

Status NebulaOSBackend::changeDirectory(const std::string& path)
{
    // For now, provide basic support by delegating to host-like behavior.
    std::error_code ec;
    std::filesystem::path fsPath(path);
    std::filesystem::current_path(fsPath, ec);
    if (ec) {
        return ioError(std::string("Change directory failed: ") + ec.message());
    }
    return {Error::None, "OK"};
}

Status NebulaOSBackend::writeFile(const std::string& path, const std::string& content)
{
    // For now, a simple host-backed file write implementation.
    std::ofstream file(path, std::ios::out | std::ios::binary);
    if (!file.is_open()) {
        return {Error::IoError, "Unable to open file for writing"};
    }
    file << content;
    if (!file.good()) {
        return {Error::IoError, "Failed to write file"};
    }
    return {Error::None, "OK"};
}

Status NebulaOSBackend::listProcesses(std::vector<process::ProcessInfo>& processes)
{
    (void)processes;
    return unsupported("NebulaOS process enumeration backend is not implemented yet");
}

Status NebulaOSBackend::currentProcess(process::ProcessInfo& info)
{
    (void)info;
    return unsupported("NebulaOS process backend is not implemented yet");
}

Status NebulaOSBackend::spawn(const std::string& command)
{
    (void)command;
    return unsupported("NebulaOS process spawning backend is not implemented yet");
}

Status NebulaOSBackend::systemInfo(system::SystemInfo& info)
{
    (void)info;
    return unsupported("NebulaOS system API is not implemented yet");
}

Status NebulaOSBackend::uname(std::string& output)
{
    (void)output;
    return unsupported("NebulaOS uname backend is not implemented yet");
}

Status NebulaOSBackend::memoryInfo(memory::MemoryInfo& info)
{
    (void)info;
    return unsupported("NebulaOS memory backend is not implemented yet");
}

Status NebulaOSBackend::now(time::TimeInfo& info)
{
    (void)info;
    return unsupported("NebulaOS time backend is not implemented yet");
}

Status NebulaOSBackend::inputState(input::InputState& state)
{
    (void)state;
    return unsupported("NebulaOS input backend is not implemented yet");
}

Status NebulaOSBackend::dispatchCommand(const std::string& command, std::vector<std::string>& output)
{
    (void)command; (void)output;
    return unsupported("NebulaOS terminal backend is not implemented yet");
}

Status NebulaOSBackend::listDevices(std::vector<devices::DeviceInfo>& devices)
{
    (void)devices;
    return unsupported("NebulaOS device enumeration backend is not implemented yet");
}

Status NebulaOSBackend::storageInfo(const std::string& path, storage::StorageInfo& info)
{
    (void)path;
    info = {};
    return unsupported("NebulaOS storage API is not implemented yet");
}

Status NebulaOSBackend::listVolumes(std::vector<storage::StorageVolume>& volumes)
{
    volumes.clear();
    return unsupported("NebulaOS storage-volume enumeration is not implemented yet");
}

SystemBackend& backend()
{
    static HostBackend active_backend;
    return active_backend;
}

} // namespace internal
} // namespace sys
} // namespace nebula
