#include "apps/app_center/app_center.hpp"

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace nebula {

namespace {

std::string formatAvailability(bool available)
{
    return available ? "Available" : "Unavailable";
}

} // namespace

AppCenterWindow::AppCenterWindow(std::string title, float w, float h)
    : Window(std::move(title), w, h)
{
    rebuildCatalog();
    refreshFilteredApps();
}

void AppCenterWindow::setOpen(bool open)
{
    open_ = open;
}

bool AppCenterWindow::isOpen() const
{
    return open_;
}

void AppCenterWindow::setDesktop(Desktop* desktop)
{
    desktop_ = desktop;
}

void AppCenterWindow::rebuildCatalog()
{
    catalog_ = {
        {"Terminal", "Run local commands and basic system tasks.", "Utilities", true},
        {"File Manager", "Browse, open, and manage local files and folders.", "System", true},
        {"Search", "Find files and paths across the local Nebula workspace.", "Utilities", true},
        {"Settings", "Review runtime UI and system preferences.", "System", true},
        {"Text Editor", "Open and edit text files in a lightweight editor.", "Utilities", true},
        {"Calculator", "Perform quick arithmetic and local calculations.", "Utilities", true},
        {"Image Viewer", "Open and preview local images.", "Utilities", true},
        {"Color Picker", "Choose a color from the local Nebula palette tools.", "Utilities", true},
        {"System Monitor", "Inspect runtime system state and health.", "System", true},
        {"Storage Manager", "Check storage usage and mounted volumes.", "System", true},
    };

    if (catalog_.empty()) {
        selected_app_name_.clear();
        return;
    }

    if (selected_app_name_.empty()) {
        selected_app_name_ = catalog_.front().name;
    }
}

std::vector<std::string> AppCenterWindow::categoryList()
{
    return {"All", "System", "Utilities"};
}

std::string AppCenterWindow::toLower(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

void AppCenterWindow::refreshFilteredApps()
{
    filtered_apps_.clear();
    const std::string query = toLower(std::string(search_buffer_));

    for (const auto& app : catalog_) {
        bool categoryMatches = selected_category_ == "All" || app.category == selected_category_;
        if (!categoryMatches) {
            continue;
        }

        if (!query.empty()) {
            const std::string name = toLower(app.name);
            const std::string description = toLower(app.description);
            if (name.find(query) == std::string::npos && description.find(query) == std::string::npos) {
                continue;
            }
        }

        filtered_apps_.push_back(app);
    }

    if (selected_app_name_.empty() && !filtered_apps_.empty()) {
        selected_app_name_ = filtered_apps_.front().name;
    }

    if (!selected_app_name_.empty()) {
        const bool selectedVisible = std::any_of(filtered_apps_.begin(), filtered_apps_.end(), [this](const AppEntry& app) {
            return app.name == selected_app_name_;
        });
        if (!selectedVisible) {
            selected_app_name_.clear();
            if (!filtered_apps_.empty()) {
                selected_app_name_ = filtered_apps_.front().name;
            }
        }
    }
}

void AppCenterWindow::renderHeader()
{
    ImGui::Text("Application catalog");
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
}

void AppCenterWindow::renderFilters()
{
    const std::vector<std::string> categories = categoryList();
    for (std::size_t i = 0; i < categories.size(); ++i) {
        if (i > 0) {
            ImGui::SameLine();
        }

        const bool active = selected_category_ == categories[i];
        const std::string label = categories[i] + "##AppCenterCategory_" + std::to_string(i);
        if (ImGui::Selectable(label.c_str(), active, ImGuiSelectableFlags_None)) {
            selected_category_ = categories[i];
            refreshFilteredApps();
        }
    }

    ImGui::Spacing();
    ImGui::InputText("Search##AppCenterSearch", search_buffer_, sizeof(search_buffer_));
    if (ImGui::IsItemEdited()) {
        refreshFilteredApps();
    }
    ImGui::Spacing();
}

void AppCenterWindow::launchApp(const AppEntry& app)
{
    if (!desktop_) {
        return;
    }

    const std::string name = app.name;
    if (name == "Terminal") {
        desktop_->launchTerminal();
    } else if (name == "File Manager") {
        desktop_->launchFileManager();
    } else if (name == "Search") {
        desktop_->launchSearch();
    } else if (name == "Settings") {
        desktop_->launchSettings();
    } else if (name == "Text Editor") {
        desktop_->launchTextEditor();
    } else if (name == "Calculator") {
        desktop_->launchCalculator();
    } else if (name == "Image Viewer") {
        desktop_->launchImageViewer();
    } else if (name == "Color Picker") {
        desktop_->launchColorPicker();
    } else if (name == "System Monitor") {
        desktop_->launchSystemMonitor();
    } else if (name == "Storage Manager") {
        desktop_->launchStorageManager();
    }
}

void AppCenterWindow::renderGrid()
{
    if (filtered_apps_.empty()) {
        renderEmptyState("No apps match the current filter.");
        return;
    }

    constexpr int columns = 3;
    if (ImGui::BeginTable("AppCenterGrid", columns, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("App", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("App", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("App", ImGuiTableColumnFlags_WidthStretch);

        for (std::size_t i = 0; i < filtered_apps_.size(); ++i) {
            if (i % columns == 0) {
                ImGui::TableNextRow();
            }

            const AppEntry& app = filtered_apps_[i];
            ImGui::TableSetColumnIndex(static_cast<int>(i % columns));
            ImGui::PushID((std::string("AppCard_") + app.name + "_" + std::to_string(i)).c_str());
            ImGui::BeginGroup();

            if (ImGui::Selectable((std::string("##AppSelection_") + app.name + "_" + std::to_string(i)).c_str(), selected_app_name_ == app.name, ImGuiSelectableFlags_AllowDoubleClick)) {
                selected_app_name_ = app.name;
            }

            ImGui::TextUnformatted(app.name.c_str());
            ImGui::TextWrapped("%s", app.description.c_str());
            ImGui::TextColored(ImVec4(0.62f, 0.78f, 1.0f, 1.0f), "%s", app.category.c_str());
            ImGui::TextDisabled("%s", formatAvailability(app.available).c_str());

            const std::string launchLabel = std::string("Open##AppCenterLaunch_") + app.name + "_" + std::to_string(i);
            if (ImGui::Button(launchLabel.c_str())) {
                selected_app_name_ = app.name;
                launchApp(app);
            }

            ImGui::EndGroup();
            ImGui::PopID();
        }

        ImGui::EndTable();
    }
}

void AppCenterWindow::renderDetails()
{
    const auto it = std::find_if(filtered_apps_.begin(), filtered_apps_.end(), [this](const AppEntry& app) {
        return app.name == selected_app_name_;
    });

    if (it == filtered_apps_.end()) {
        if (!filtered_apps_.empty()) {
            selected_app_name_ = filtered_apps_.front().name;
        }
        return;
    }

    const AppEntry& app = *it;
    ImGui::BeginChild("AppCenterDetails", ImVec2(0.0f, 0.0f), true, ImGuiWindowFlags_NoScrollbar);
    ImGui::Text("Details");
    ImGui::Separator();
    ImGui::Text("Name: %s", app.name.c_str());
    ImGui::Text("Category: %s", app.category.c_str());
    ImGui::Text("Availability: %s", formatAvailability(app.available).c_str());
    ImGui::Spacing();
    ImGui::TextWrapped("Description:\n%s", app.description.c_str());
    ImGui::Spacing();

    if (ImGui::Button((std::string("Launch##AppCenterDetail_") + app.name).c_str())) {
        launchApp(app);
    }
    ImGui::EndChild();
}

void AppCenterWindow::renderEmptyState(const std::string& message) const
{
    ImGui::TextDisabled("%s", message.c_str());
}

void AppCenterWindow::render()
{
    if (!open_) {
        return;
    }

    ImGui::SetNextWindowSize(size_, ImGuiCond_FirstUseEver);
    if (ImGui::Begin(title_.c_str(), &open_)) {
        renderHeader();
        renderFilters();

        ImGui::BeginChild("AppCenterMain", ImVec2(0.0f, 0.0f), false);
        if (ImGui::BeginTable("AppCenterLayout", 2, ImGuiTableFlags_Resizable | ImGuiTableFlags_NoBordersInBodyUntilResize)) {
            ImGui::TableSetupColumn("Catalog", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Details", ImGuiTableColumnFlags_WidthFixed, 260.0f);
            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            renderGrid();

            ImGui::TableSetColumnIndex(1);
            renderDetails();

            ImGui::EndTable();
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

} // namespace nebula
