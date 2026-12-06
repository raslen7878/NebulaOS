#pragma once

#include <string>
#include <vector>

#include "imgui.h"
#include "nebula/sys/filesystem.hpp"
#include "nebula/sys/storage.hpp"
#include "nebula/ui.hpp"

namespace nebula {

class Desktop;

class StorageManagerWindow : public Window {
public:
    StorageManagerWindow(std::string title = "Storage Manager", float w = 900.0f, float h = 620.0f);
    ~StorageManagerWindow() override = default;

    void render() override;
    void setOpen(bool open);
    bool isOpen() const;
    void setDesktop(Desktop* desktop);

private:
    void refresh();
    void renderOverview();
    void renderUsage();
    void renderDeviceTable();
    static std::string formatBytes(std::uint64_t bytes);
    static std::string formatPercent(std::uint64_t used, std::uint64_t total);

    Desktop* desktop_ = nullptr;
    sys::storage::StorageInfo storage_info_;
    std::vector<sys::storage::StorageVolume> volumes_;
    std::string status_message_;
    bool status_is_error_ = false;
    bool has_storage_data_ = false;
    bool has_volume_data_ = false;
};

} // namespace nebula
