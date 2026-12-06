#include "apps/storage_manager/storage_manager.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace nebula {

namespace {

std::string trim(const std::string& value)
{
    const std::size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const std::size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

bool pathStartsWith(const std::string& path, const std::string& prefix)
{
    if (prefix == "/") {
        return true;
    }
    if (path == prefix) {
        return true;
    }
    return path.compare(0, prefix.size(), prefix) == 0 && (path.size() == prefix.size() || path[prefix.size()] == '/');
}

std::string formatBytesValue(std::uint64_t bytes)
{
    static const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double value = static_cast<double>(bytes);
    std::size_t unitIndex = 0;
    while (value >= 1024.0 && unitIndex < 4) {
        value /= 1024.0;
        ++unitIndex;
    }
    std::ostringstream stream;
    stream.precision(2);
    stream << std::fixed << value << " " << units[unitIndex];
    return stream.str();
}

} // namespace

StorageManagerWindow::StorageManagerWindow(std::string title, float w, float h)
    : Window(std::move(title), w, h)
{
    status_message_ = "Refreshing storage...";
    refresh();
}

void StorageManagerWindow::setOpen(bool open)
{
    open_ = open;
}

bool StorageManagerWindow::isOpen() const
{
    return open_;
}

void StorageManagerWindow::setDesktop(Desktop* desktop)
{
    desktop_ = desktop;
}

void StorageManagerWindow::refresh()
{
    status_message_ = "Refreshing storage...";
    status_is_error_ = false;

    std::string cwd;
    const nebula::sys::Status cwdStatus = nebula::sys::filesystem::currentDirectory(cwd);
    if (!cwdStatus) {
        storage_info_ = {};
        has_storage_data_ = false;
        status_message_ = "Current path unavailable";
        status_is_error_ = true;
        return;
    }

    const sys::Status storageStatus = sys::storage::info(cwd, storage_info_);
    if (!storageStatus) {
        storage_info_ = {};
        has_storage_data_ = false;
        status_message_ = storageStatus.message.empty() ? "Storage API unavailable" : storageStatus.message;
        status_is_error_ = true;
    } else {
        has_storage_data_ = storage_info_.supported;
        status_message_ = "Storage information refreshed";
        status_is_error_ = false;
    }

    std::vector<sys::storage::StorageVolume> volumeList;
    const sys::Status volumeStatus = sys::storage::listVolumes(volumeList);
    if (volumeStatus && !volumeList.empty()) {
        volumes_ = std::move(volumeList);
        has_volume_data_ = true;
    } else {
        volumes_.clear();
        has_volume_data_ = false;
        if (!volumeStatus && volumeStatus.code == sys::Error::NotSupported) {
            status_message_ = "Storage information refreshed (device enumeration not supported)";
        }
    }
}

std::string StorageManagerWindow::formatBytes(std::uint64_t bytes)
{
    return formatBytesValue(bytes);
}

std::string StorageManagerWindow::formatPercent(std::uint64_t used, std::uint64_t total)
{
    if (total == 0) {
        return "0.00%";
    }
    const double percentage = (static_cast<double>(used) / static_cast<double>(total)) * 100.0;
    std::ostringstream stream;
    stream.precision(2);
    stream << std::fixed << percentage << "%";
    return stream.str();
}

void StorageManagerWindow::renderOverview()
{
    ImGui::Text("Overview");
    ImGui::Separator();

    if (!has_storage_data_ || !storage_info_.supported) {
        ImGui::TextDisabled("Current filesystem/path: Unavailable");
        ImGui::TextDisabled("Total storage: Not supported");
        ImGui::TextDisabled("Used storage: Not supported");
        ImGui::TextDisabled("Free storage: Not supported");
        ImGui::TextDisabled("Filesystem type: Not supported");
        ImGui::TextDisabled("Mount point: Not supported");
        return;
    }

    ImGui::Text("Current filesystem/path: %s", storage_info_.path.empty() ? "Unavailable" : storage_info_.path.c_str());
    ImGui::Text("Total storage: %s", formatBytes(storage_info_.total_bytes).c_str());
    ImGui::Text("Used storage: %s", formatBytes(storage_info_.used_bytes).c_str());
    ImGui::Text("Free storage: %s", formatBytes(storage_info_.free_bytes).c_str());
    ImGui::Text("Filesystem type: %s", storage_info_.filesystem_type.empty() ? "Unavailable" : storage_info_.filesystem_type.c_str());
    ImGui::Text("Mount point: %s", storage_info_.mount_point.empty() ? "Unavailable" : storage_info_.mount_point.c_str());
}

void StorageManagerWindow::renderUsage()
{
    ImGui::Text("Storage usage");
    ImGui::Separator();

    if (!has_storage_data_ || !storage_info_.supported || storage_info_.total_bytes == 0) {
        ImGui::TextDisabled("Storage statistics are not currently exposed by the backend.");
        return;
    }

    const std::uint64_t used = storage_info_.used_bytes;
    const std::uint64_t total = storage_info_.total_bytes;
    const float percent = total == 0 ? 0.0f : static_cast<float>(used) / static_cast<float>(total);

    ImGui::Text("Used: %s / %s (%s)", formatBytes(used).c_str(), formatBytes(total).c_str(), formatPercent(used, total).c_str());
    ImGui::ProgressBar(percent, ImVec2(-1.0f, 18.0f), "");
    ImGui::Text("Free: %s", formatBytes(storage_info_.free_bytes).c_str());
}

void StorageManagerWindow::renderDeviceTable()
{
    ImGui::Text("Devices / filesystems");
    ImGui::Separator();

    if (!has_volume_data_ || volumes_.empty()) {
        ImGui::TextDisabled("Storage device enumeration is not supported by the current backend");
        return;
    }

    if (ImGui::BeginTable("StorageManagerDevices", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable)) {
        ImGui::TableSetupColumn("Name");
        ImGui::TableSetupColumn("Type");
        ImGui::TableSetupColumn("Mount Point");
        ImGui::TableSetupColumn("Total");
        ImGui::TableSetupColumn("Used");
        ImGui::TableSetupColumn("Actions");
        ImGui::TableHeadersRow();

        for (std::size_t i = 0; i < volumes_.size(); ++i) {
            const auto& volume = volumes_[i];
            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted(volume.name.empty() ? "Unavailable" : volume.name.c_str());

            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(volume.type.empty() ? "Unavailable" : volume.type.c_str());

            ImGui::TableSetColumnIndex(2);
            ImGui::TextUnformatted(volume.mount_point.empty() ? "Unavailable" : volume.mount_point.c_str());

            ImGui::TableSetColumnIndex(3);
            ImGui::TextUnformatted(formatBytes(volume.total_bytes).c_str());

            ImGui::TableSetColumnIndex(4);
            ImGui::TextUnformatted(formatBytes(volume.used_bytes).c_str());

            ImGui::TableSetColumnIndex(5);
            if (!volume.mount_point.empty() && desktop_) {
                if (ImGui::Button((std::string("Open##") + std::to_string(i)).c_str())) {
                    desktop_->openFileManagerAtPath(volume.mount_point);
                }
            } else {
                ImGui::TextDisabled("N/A");
            }
        }

        ImGui::EndTable();
    }
}

void StorageManagerWindow::render()
{
    if (!open_) {
        return;
    }

    ImGui::SetNextWindowSize(size_, ImGuiCond_FirstUseEver);
    if (ImGui::Begin(title_.c_str(), &open_)) {
        if (ImGui::Button("Refresh")) {
            refresh();
        }

        ImGui::SameLine();
        if (status_is_error_) {
            ImGui::TextColored(ImVec4(0.95f, 0.55f, 0.55f, 1.0f), "%s", status_message_.c_str());
        } else {
            ImGui::TextUnformatted(status_message_.c_str());
        }

        ImGui::Spacing();
        renderOverview();
        ImGui::Spacing();
        renderUsage();
        ImGui::Spacing();
        renderDeviceTable();
    }
    ImGui::End();
}

} // namespace nebula
