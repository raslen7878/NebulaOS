#include "apps/system_monitor/system_monitor.hpp"

#include <iomanip>
#include <sstream>
#include <vector>

#include "nebula/sys/internal/backend.hpp"
#include "nebula/sys/memory.hpp"
#include "nebula/sys/process.hpp"
#include "nebula/sys/system.hpp"
#include "nebula/sys/time.hpp"

namespace nebula {

namespace {

void renderStatRow(const char* label, const std::string& value)
{
    ImGui::TextUnformatted(label);
    ImGui::SameLine();
    ImGui::TextUnformatted(value.c_str());
}

} // namespace

SystemMonitorWindow::SystemMonitorWindow(std::string title, float w, float h)
    : Window(std::move(title), w, h)
{
    refreshData();
}

void SystemMonitorWindow::setOpen(bool open)
{
    open_ = open;
}

bool SystemMonitorWindow::isOpen() const
{
    return open_;
}

std::string SystemMonitorWindow::formatBytes(std::uint64_t bytes)
{
    static const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double value = static_cast<double>(bytes);
    int unit_index = 0;
    while (value >= 1024.0 && unit_index < 4) {
        value /= 1024.0;
        ++unit_index;
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(value >= 10.0 ? 0 : 1) << value << " " << units[unit_index];
    return oss.str();
}

std::string SystemMonitorWindow::formatDuration(std::uint64_t seconds)
{
    if (seconds == 0) {
        return "0s";
    }

    const std::uint64_t days = seconds / 86400ULL;
    const std::uint64_t hours = (seconds % 86400ULL) / 3600ULL;
    const std::uint64_t minutes = (seconds % 3600ULL) / 60ULL;
    const std::uint64_t secs = seconds % 60ULL;

    std::ostringstream oss;
    if (days > 0) {
        oss << days << "d " << hours << "h";
    } else if (hours > 0) {
        oss << hours << "h " << minutes << "m";
    } else if (minutes > 0) {
        oss << minutes << "m " << secs << "s";
    } else {
        oss << secs << "s";
    }
    return oss.str();
}

void SystemMonitorWindow::refreshData()
{
    // System info
    nebula::sys::system::SystemInfo sys_info;
    if (nebula::sys::system::info(sys_info)) {
        os_name_ = sys_info.os_name.empty() ? "Not available" : sys_info.os_name;
        kernel_name_ = sys_info.kernel_name.empty() ? "Not available" : sys_info.kernel_name;
        architecture_ = sys_info.architecture.empty() ? "Not available" : sys_info.architecture;
    } else {
        os_name_ = "Not available";
        kernel_name_ = "Not available";
        architecture_ = "Not available";
    }

    auto& backend = nebula::sys::internal::backend();
    if (dynamic_cast<nebula::sys::internal::HostBackend*>(&backend)) {
        backend_name_ = "HostBackend";
    } else if (dynamic_cast<nebula::sys::internal::NebulaOSBackend*>(&backend)) {
        backend_name_ = "NebulaOSBackend";
    } else {
        backend_name_ = "Unknown";
    }

    renderer_name_ = ImGui::GetIO().BackendRendererName ? ImGui::GetIO().BackendRendererName : "Unknown";

    // Memory info
    nebula::sys::memory::MemoryInfo mem_info;
    total_ram_bytes_ = 0;
    available_ram_bytes_ = 0;
    used_ram_bytes_ = 0;
    memory_percent_ = 0.0f;
    if (nebula::sys::memory::info(mem_info)) {
        total_ram_bytes_ = mem_info.total_bytes;
        available_ram_bytes_ = mem_info.available_bytes;
        used_ram_bytes_ = mem_info.used_bytes;
        if (total_ram_bytes_ > 0) {
            memory_percent_ = static_cast<float>(used_ram_bytes_ * 100ULL / total_ram_bytes_);
            if (memory_percent_ > 100.0f) {
                memory_percent_ = 100.0f;
            }
        }
    }

    // Process info
    nebula::sys::process::ProcessInfo proc_info;
    process_info_available_ = static_cast<bool>(nebula::sys::process::currentProcess(proc_info));
    if (process_info_available_) {
        pid_ = proc_info.pid;
        ppid_ = proc_info.ppid;
        process_name_ = proc_info.name.empty() ? "Not available" : proc_info.name;
        process_state_ = proc_info.state.empty() ? "Not available" : proc_info.state;
    } else {
        pid_ = 0;
        ppid_ = 0;
        process_name_ = "Not available";
        process_state_ = "Not available";
    }

    std::vector<nebula::sys::process::ProcessInfo> process_list;
    process_enumeration_available_ = static_cast<bool>(nebula::sys::process::listProcesses(process_list));

    // Time / uptime
    nebula::sys::time::TimeInfo time_info;
    if (nebula::sys::time::now(time_info)) {
        uptime_text_ = formatDuration(time_info.seconds);
    } else {
        uptime_text_ = "Not available";
    }

    data_ready_ = true;
    last_refresh_time_ = ImGui::GetTime();
}

void SystemMonitorWindow::renderSystemCard()
{
    ImGui::BeginChild("system_card", ImVec2(0.0f, 180.0f), true);
    ImGui::Text("SYSTEM");
    ImGui::Separator();
    renderStatRow("OS: ", os_name_);
    renderStatRow("Kernel: ", kernel_name_);
    renderStatRow("Architecture: ", architecture_);
    renderStatRow("Backend: ", backend_name_);
    renderStatRow("Renderer: ", renderer_name_);
    ImGui::EndChild();
}

void SystemMonitorWindow::renderMemoryCard()
{
    ImGui::BeginChild("memory_card", ImVec2(0.0f, 180.0f), true);
    ImGui::Text("MEMORY");
    ImGui::Separator();

    if (total_ram_bytes_ > 0) {
        ImGui::Text("Used / Total: %s / %s", formatBytes(used_ram_bytes_).c_str(), formatBytes(total_ram_bytes_).c_str());
        ImGui::ProgressBar(memory_percent_ / 100.0f, ImVec2(-1.0f, 20.0f));
        ImGui::SameLine();
        ImGui::Text("%.0f%%", memory_percent_);

        ImGui::Text("Available: %s", formatBytes(available_ram_bytes_).c_str());
    } else {
        ImGui::TextDisabled("Memory information: Not available");
        ImGui::ProgressBar(0.0f, ImVec2(-1.0f, 20.0f));
    }

    ImGui::EndChild();
}

void SystemMonitorWindow::renderProcessCard()
{
    ImGui::BeginChild("process_card", ImVec2(0.0f, 180.0f), true);
    ImGui::Text("PROCESS");
    ImGui::Separator();

    if (process_info_available_) {
        ImGui::Text("PID: %u", pid_);
        ImGui::Text("PPID: %u", ppid_);
        ImGui::Text("Name: %s", process_name_.c_str());
        ImGui::Text("State: %s", process_state_.c_str());
    } else {
        ImGui::TextDisabled("Current process information: Not available");
    }

    if (process_enumeration_available_) {
        ImGui::Text("Process enumeration: Available");
    } else {
        ImGui::TextDisabled("Process enumeration is not available in the current backend.");
    }

    ImGui::EndChild();
}

void SystemMonitorWindow::renderTimeCard()
{
    ImGui::BeginChild("time_card", ImVec2(0.0f, 110.0f), true);
    ImGui::Text("TIME / STATUS");
    ImGui::Separator();
    ImGui::Text("Uptime: %s", uptime_text_.c_str());
    ImGui::Text("Refresh: %.1fs", refresh_interval_seconds_);
    ImGui::EndChild();
}

void SystemMonitorWindow::render()
{
    if (!open_) {
        return;
    }

    if (ImGui::GetTime() - last_refresh_time_ >= refresh_interval_seconds_) {
        refreshData();
    }

    ImGui::SetNextWindowSize(size_, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(title_.c_str(), &open_)) {
        ImGui::End();
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 6.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.12f, 0.16f, 0.23f, 1.0f));

    if (ImGui::BeginTable("system_monitor_grid", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        renderSystemCard();

        ImGui::TableSetColumnIndex(1);
        renderMemoryCard();

        ImGui::EndTable();
    }

    ImGui::Spacing();
    renderProcessCard();
    ImGui::Spacing();
    renderTimeCard();

    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
    ImGui::End();
}

} // namespace nebula
