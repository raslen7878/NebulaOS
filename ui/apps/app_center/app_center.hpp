#pragma once

#include <string>
#include <vector>

#include "imgui.h"
#include "nebula/ui.hpp"

namespace nebula {

class Desktop;

class AppCenterWindow : public Window {
public:
    AppCenterWindow(std::string title = "Nebula App Center", float w = 1000.0f, float h = 700.0f);
    ~AppCenterWindow() override = default;

    void render() override;

    void setOpen(bool open);
    bool isOpen() const;
    void setDesktop(Desktop* desktop);

private:
    struct AppEntry {
        std::string name;
        std::string description;
        std::string category;
        bool available = true;
    };

    void rebuildCatalog();
    void refreshFilteredApps();
    void renderHeader();
    void renderFilters();
    void renderGrid();
    void renderDetails();
    void renderEmptyState(const std::string& message) const;
    void launchApp(const AppEntry& app);
    static std::string toLower(std::string value);
    static std::vector<std::string> categoryList();

    Desktop* desktop_ = nullptr;
    std::vector<AppEntry> catalog_;
    std::vector<AppEntry> filtered_apps_;
    char search_buffer_[256] = {};
    std::string selected_category_ = "All";
    std::string selected_app_name_;
};

} // namespace nebula
