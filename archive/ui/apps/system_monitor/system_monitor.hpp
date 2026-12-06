#pragma once

#include <cstdint>
#include <string>

#include "imgui.h"
#include "nebula/ui.hpp"

namespace nebula {

class SystemMonitorWindow : public Window {
public:
    SystemMonitorWindow(std::string title = "Nebula System Monitor", float w = 900.0f, float h = 560.0f);
    ~SystemMonitorWindow() override = default;

    void render() override;
    void setOpen(bool open);
    bool isOpen() const;

private:
    void refreshData();
    void renderSystemCard();
    void renderMemoryCard();
    void renderProcessCard();
    void renderTimeCard();

    static std::string formatBytes(std::uint64_t bytes);
    static std::string formatDuration(std::uint64_t seconds);

    std::string os_name_ = "Not available";
    std::string kernel_name_ = "Not available";
    std::string architecture_ = "Not available";
    std::string backend_name_ = "Not available";
    std::string renderer_name_ = "Not available";
    std::string uptime_text_ = "Not available";
    std::string process_name_ = "Not available";
    std::string process_state_ = "Not available";
    std::uint32_t pid_ = 0;
    std::uint32_t ppid_ = 0;
    std::uint64_t total_ram_bytes_ = 0;
    std::uint64_t available_ram_bytes_ = 0;
    std::uint64_t used_ram_bytes_ = 0;
    float memory_percent_ = 0.0f;
    bool process_info_available_ = false;
    bool process_enumeration_available_ = false;
    bool data_ready_ = false;
    double last_refresh_time_ = 0.0;
    double refresh_interval_seconds_ = 1.0;
};

} // namespace nebula
