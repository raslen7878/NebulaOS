#pragma once

#include <memory>
#include <string>
#include <vector>

#include "imgui.h"

namespace nebula {

class Renderer {
public:
    virtual ~Renderer() = default;
    virtual bool init(void* windowHandle = nullptr, void* contextHandle = nullptr) = 0;
    virtual void shutdown() = 0;
    virtual void newFrame() = 0;
    virtual void render() = 0;
    virtual const char* name() const noexcept = 0;
};

class SdlOpenGlRenderer final : public Renderer {
public:
    SdlOpenGlRenderer();
    ~SdlOpenGlRenderer() override;

    bool init(void* windowHandle = nullptr, void* contextHandle = nullptr) override;
    void shutdown() override;
    void newFrame() override;
    void render() override;
    const char* name() const noexcept override;

private:
    void* window_ = nullptr;
    void* context_ = nullptr;
    bool initialized_ = false;
};

class NebulaFramebufferRenderer final : public Renderer {
public:
    NebulaFramebufferRenderer() = default;
    ~NebulaFramebufferRenderer() override = default;

    bool init(void* windowHandle = nullptr, void* contextHandle = nullptr) override;
    void shutdown() override;
    void newFrame() override;
    void render() override;
    const char* name() const noexcept override;

private:
    bool initialized_ = false;
};

struct Theme {
    ImVec4 background = ImVec4(0.07f, 0.09f, 0.14f, 1.00f);
    ImVec4 panel = ImVec4(0.14f, 0.19f, 0.28f, 1.00f);
    ImVec4 accent = ImVec4(0.27f, 0.63f, 1.00f, 1.00f);
    ImVec4 text = ImVec4(0.92f, 0.96f, 1.00f, 1.00f);
    ImVec4 muted = ImVec4(0.66f, 0.76f, 0.88f, 1.00f);
    ImVec4 success = ImVec4(0.45f, 0.74f, 0.62f, 1.00f);
    float radius = 8.0f;
    float padding = 12.0f;

    void apply() const;
};

class Window {
public:
    Window(std::string title = "Nebula Window", float w = 420.0f, float h = 260.0f);
    virtual ~Window() = default;

    void setOpen(bool open);
    bool isOpen() const;
    virtual void render();

protected:
    std::string title_;
    ImVec2 size_;
    bool open_;
};

class Button {
public:
    explicit Button(std::string label = "Button");
    bool render();

private:
    std::string label_;
};

class Panel {
public:
    explicit Panel(std::string title = "Panel");
    void render();

private:
    std::string title_;
};

class TerminalWindow;
class FileManagerWindow;
class SettingsWindow;
class SystemMonitorWindow;
class TextEditorWindow;
class CalculatorWindow;
class ImageViewerWindow;
class ColorPickerWindow;
class SearchWindow;
class StorageManagerWindow;
class AppCenterWindow;

class Desktop {
public:
    Desktop();
    ~Desktop();

    void addWindow(std::unique_ptr<Window> window);
    void launchTerminal();
    void closeTerminal();
    void launchFileManager();
    void openFileManagerAtPath(const std::string& path);
    void closeFileManager();
    void launchSearch();
    void closeSearch();
    void launchAppCenter();
    void closeAppCenter();
    void launchSettings();
    void closeSettings();
    void launchSystemMonitor();
    void closeSystemMonitor();
    void launchTextEditor();
    void openTextEditorAtPath(const std::string& path);
    void closeTextEditor();
    void launchCalculator();
    void closeCalculator();
    void launchImageViewer();
    void openImageViewerAtPath(const std::string& path);
    void closeImageViewer();
    void launchColorPicker();
    void closeColorPicker();
    void launchStorageManager();
    void closeStorageManager();
    void render();

private:
    std::vector<std::unique_ptr<Window>> windows_;
    std::unique_ptr<TerminalWindow> terminal_window_;
    std::unique_ptr<FileManagerWindow> file_manager_window_;
    std::unique_ptr<SearchWindow> search_window_;
    std::unique_ptr<AppCenterWindow> app_center_window_;
    std::unique_ptr<StorageManagerWindow> storage_manager_window_;
    std::unique_ptr<SettingsWindow> settings_window_;
    std::unique_ptr<SystemMonitorWindow> system_monitor_window_;
    std::unique_ptr<TextEditorWindow> text_editor_window_;
    std::unique_ptr<CalculatorWindow> calculator_window_;
    std::unique_ptr<ImageViewerWindow> image_viewer_window_;
    std::unique_ptr<ColorPickerWindow> color_picker_window_;
    bool terminal_open_ = false;
    bool file_manager_open_ = false;
    bool search_open_ = false;
    bool app_center_open_ = false;
    bool settings_open_ = false;
    bool system_monitor_open_ = false;
    bool text_editor_open_ = false;
    bool calculator_open_ = false;
    bool image_viewer_open_ = false;
    bool color_picker_open_ = false;
    bool storage_manager_open_ = false;
};

namespace ui {
using Theme = nebula::Theme;
using Window = nebula::Window;
using Button = nebula::Button;
using Panel = nebula::Panel;
using Desktop = nebula::Desktop;

namespace theme {
    inline Theme& current();
}

namespace style {
inline void applyCommonFrameStyle()
{
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowPadding = ImVec2(12.0f, 10.0f);
    style.FramePadding = ImVec2(8.0f, 6.0f);
    style.ItemSpacing = ImVec2(8.0f, 7.0f);
    style.ItemInnerSpacing = ImVec2(6.0f, 5.0f);
    style.CellPadding = ImVec2(8.0f, 6.0f);
    style.ScrollbarSize = 10.0f;
    style.GrabMinSize = 10.0f;
    style.WindowRounding = 10.0f;
    style.ChildRounding = 10.0f;
    style.FrameRounding = 7.0f;
    style.PopupRounding = 9.0f;
    style.ScrollbarRounding = 8.0f;
    style.GrabRounding = 5.0f;
    style.TabRounding = 8.0f;
}

inline void sectionHeader(const char* label)
{
    const Theme& current = theme::current();
    ImGui::TextColored(current.accent, "%s", label);
    ImGui::Separator();
}

inline void pushSecondaryButtonStyle()
{
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.19f, 0.26f, 0.37f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.25f, 0.34f, 0.48f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.16f, 0.21f, 0.31f, 1.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 7.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 6.0f));
}

inline void pushPrimaryButtonStyle()
{
    const Theme& current = theme::current();
    ImGui::PushStyleColor(ImGuiCol_Button, current.accent);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(current.accent.x * 1.12f, current.accent.y * 1.12f, current.accent.z * 1.12f, current.accent.w));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(current.accent.x * 0.88f, current.accent.y * 0.88f, current.accent.z * 0.88f, current.accent.w));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 7.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 6.0f));
}

inline void statusPill(const char* label, const ImVec4& tint)
{
    ImGui::PushStyleColor(ImGuiCol_Button, tint);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, tint);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, tint);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 999.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10.0f, 4.0f));
    ImGui::Button(label);
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(3);
}

} // namespace style

inline void applyTheme(const Theme& theme)
{
    theme.apply();
    style::applyCommonFrameStyle();
}

// Central theme access for runtime changes from Settings
namespace theme {
    inline Theme& current()
    {
        static Theme t;
        return t;
    }
}

} // namespace ui

} // namespace nebula
