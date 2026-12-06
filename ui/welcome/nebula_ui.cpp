#include "nebula/ui.hpp"

#include <algorithm>

#include "apps/terminal/terminal.hpp"
#include "apps/file_manager/file_manager.hpp"
#include "apps/settings/settings.hpp"
#include "apps/system_monitor/system_monitor.hpp"
#include "apps/text_editor/text_editor.hpp"
#include "apps/calculator/calculator.hpp"
#include "apps/image_viewer/image_viewer.hpp"
#include "apps/color_picker/color_picker.hpp"
#include "apps/search/search.hpp"
#include "apps/storage_manager/storage_manager.hpp"
#include "apps/app_center/app_center.hpp"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"

namespace nebula {

SdlOpenGlRenderer::SdlOpenGlRenderer() = default;

SdlOpenGlRenderer::~SdlOpenGlRenderer()
{
    shutdown();
}

bool SdlOpenGlRenderer::init(void* windowHandle, void* contextHandle)
{
    if (initialized_) {
        return true;
    }

    if (!windowHandle || !contextHandle) {
        return false;
    }

    window_ = windowHandle;
    context_ = contextHandle;

    ImGui_ImplSDL2_InitForOpenGL(static_cast<SDL_Window*>(window_), context_);
    ImGui_ImplOpenGL3_Init();
    initialized_ = true;
    return true;
}

void SdlOpenGlRenderer::shutdown()
{
    if (!initialized_) {
        return;
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    initialized_ = false;
    window_ = nullptr;
    context_ = nullptr;
}

void SdlOpenGlRenderer::newFrame()
{
    if (!initialized_) {
        return;
    }

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
}

void SdlOpenGlRenderer::render()
{
    if (!initialized_) {
        return;
    }

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

const char* SdlOpenGlRenderer::name() const noexcept
{
    return "SDL2/OpenGL";
}

bool NebulaFramebufferRenderer::init(void* /*windowHandle*/, void* /*contextHandle*/)
{
    initialized_ = true;
    return true;
}

void NebulaFramebufferRenderer::shutdown()
{
    initialized_ = false;
}

void NebulaFramebufferRenderer::newFrame()
{
    // placeholder for future NebulaOS framebuffer backend
}

void NebulaFramebufferRenderer::render()
{
    // placeholder for future NebulaOS framebuffer backend
}

const char* NebulaFramebufferRenderer::name() const noexcept
{
    return "NebulaOS Framebuffer (stub)";
}


void Theme::apply() const
{
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = radius;
    style.ChildRounding = radius;
    style.FrameRounding = radius;
    style.PopupRounding = radius;
    style.ScrollbarRounding = radius;
    style.GrabRounding = radius;
    style.TabRounding = radius;
    style.WindowPadding = ImVec2(padding, padding);
    style.FramePadding = ImVec2(padding * 0.6f, padding * 0.5f);
    style.ItemSpacing = ImVec2(padding * 0.75f, padding * 0.6f);
    style.ItemInnerSpacing = ImVec2(padding * 0.5f, padding * 0.5f);
    style.CellPadding = ImVec2(padding * 0.65f, padding * 0.5f);
    style.ScrollbarSize = 10.0f;
    style.GrabMinSize = 10.0f;

    ImVec4* colors = ImGui::GetStyle().Colors;
    colors[ImGuiCol_WindowBg] = background;
    colors[ImGuiCol_Header] = accent;
    colors[ImGuiCol_HeaderHovered] = ImVec4(accent.x * 1.15f, accent.y * 1.15f, accent.z * 1.15f, accent.w);
    colors[ImGuiCol_HeaderActive] = accent;
    colors[ImGuiCol_Button] = accent;
    colors[ImGuiCol_ButtonHovered] = ImVec4(accent.x * 1.10f, accent.y * 1.10f, accent.z * 1.10f, accent.w);
    colors[ImGuiCol_ButtonActive] = ImVec4(accent.x * 0.90f, accent.y * 0.90f, accent.z * 0.90f, accent.w);
    colors[ImGuiCol_Text] = text;
    colors[ImGuiCol_TextDisabled] = muted;
    colors[ImGuiCol_FrameBg] = panel;
    colors[ImGuiCol_FrameBgHovered] = ImVec4(panel.x * 1.06f, panel.y * 1.06f, panel.z * 1.06f, 1.0f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(panel.x * 1.10f, panel.y * 1.10f, panel.z * 1.10f, 1.0f);
    colors[ImGuiCol_PopupBg] = panel;
    colors[ImGuiCol_TitleBg] = background;
    colors[ImGuiCol_TitleBgActive] = background;
    colors[ImGuiCol_TitleBgCollapsed] = background;
    colors[ImGuiCol_MenuBarBg] = panel;
    colors[ImGuiCol_Separator] = ImVec4(text.x, text.y, text.z, 0.25f);
    colors[ImGuiCol_Border] = ImVec4(text.x, text.y, text.z, 0.10f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    colors[ImGuiCol_ResizeGrip] = accent;
    colors[ImGuiCol_ResizeGripHovered] = ImVec4(accent.x * 1.10f, accent.y * 1.10f, accent.z * 1.10f, accent.w);
    colors[ImGuiCol_ResizeGripActive] = ImVec4(accent.x * 1.20f, accent.y * 1.20f, accent.z * 1.20f, accent.w);
    colors[ImGuiCol_SliderGrab] = accent;
    colors[ImGuiCol_SliderGrabActive] = accent;
}

Window::Window(std::string title, float w, float h)
    : title_(std::move(title)), size_(w, h), open_(true)
{
}

void Window::setOpen(bool open)
{
    open_ = open;
}

bool Window::isOpen() const
{
    return open_;
}

void Window::render()
{
    if (!open_) return;

    ImGui::SetNextWindowSize(size_, ImGuiCond_FirstUseEver);
    if (ImGui::Begin(title_.c_str(), &open_)) {
        ImGui::TextUnformatted("NebulaOS UI");
        ImGui::Separator();
        ImGui::TextUnformatted("NebulaUI -> Dear ImGui -> Host Renderer");
        ImGui::TextWrapped("Minimal host-side demo for NebulaOS UI integration. This is intentionally small and safe to evolve.");
        ImGui::Spacing();
        if (ImGui::Button("Open Panel")) {
        }
        ImGui::SameLine();
        if (ImGui::Button("Refresh")) {
        }
        ImGui::Spacing();
        ImGui::Text("Status: ready");
    }
    ImGui::End();
}

Button::Button(std::string label)
    : label_(std::move(label))
{
}

bool Button::render()
{
    return ImGui::Button(label_.c_str());
}

Panel::Panel(std::string title)
    : title_(std::move(title))
{
}

void Panel::render()
{
    if (ImGui::BeginChild(title_.c_str(), ImVec2(0.0f, 120.0f), true)) {
        ImGui::TextUnformatted("NebulaOS control panel");
        ImGui::Separator();
        ImGui::TextUnformatted("Theme: NebulaOS");
        ImGui::TextUnformatted("Renderer: host/OpenGL SDL2");
        ImGui::TextUnformatted("Backend abstraction: ready");
    }
    ImGui::EndChild();
}

Desktop::Desktop() = default;

Desktop::~Desktop() = default;

void Desktop::addWindow(std::unique_ptr<Window> window)
{
    if (window) {
        windows_.push_back(std::move(window));
    }
}

void Desktop::launchTerminal()
{
    if (!terminal_window_) {
        terminal_window_ = std::make_unique<TerminalWindow>("Nebula Terminal", 760.0f, 420.0f);
    }
    terminal_open_ = true;
    terminal_window_->setOpen(true);
}

void Desktop::closeTerminal()
{
    terminal_open_ = false;
    if (terminal_window_) {
        terminal_window_->setOpen(false);
    }
}

void Desktop::launchFileManager()
{
    if (!file_manager_window_) {
        file_manager_window_ = std::make_unique<FileManagerWindow>("Nebula File Manager", 1000.0f, 600.0f);
        file_manager_window_->setDesktop(this);
    }
    file_manager_open_ = true;
    file_manager_window_->setOpen(true);
}

void Desktop::openFileManagerAtPath(const std::string& path)
{
    launchFileManager();
    if (!path.empty() && file_manager_window_) {
        file_manager_window_->navigateTo(path);
    }
}

void Desktop::closeFileManager()
{
    file_manager_open_ = false;
    if (file_manager_window_) {
        file_manager_window_->setOpen(false);
    }
}

void Desktop::launchSearch()
{
    if (!search_window_) {
        search_window_ = std::make_unique<SearchWindow>("Nebula Search", 900.0f, 620.0f);
        search_window_->setDesktop(this);
    }
    search_open_ = true;
    search_window_->setOpen(true);
}

void Desktop::closeSearch()
{
    search_open_ = false;
    if (search_window_) {
        search_window_->setOpen(false);
    }
}

void Desktop::launchAppCenter()
{
    if (!app_center_window_) {
        app_center_window_ = std::make_unique<AppCenterWindow>("Nebula App Center", 1000.0f, 700.0f);
        app_center_window_->setDesktop(this);
    }
    app_center_open_ = true;
    app_center_window_->setOpen(true);
}

void Desktop::closeAppCenter()
{
    app_center_open_ = false;
    if (app_center_window_) {
        app_center_window_->setOpen(false);
    }
}

void Desktop::launchSettings()
{
    if (!settings_window_) {
        settings_window_ = std::make_unique<SettingsWindow>("Nebula Settings", 760.0f, 480.0f);
    }
    settings_open_ = true;
    settings_window_->setOpen(true);
}

void Desktop::closeSettings()
{
    settings_open_ = false;
    if (settings_window_) {
        settings_window_->setOpen(false);
    }
}

void Desktop::launchSystemMonitor()
{
    if (!system_monitor_window_) {
        system_monitor_window_ = std::make_unique<SystemMonitorWindow>("Nebula System Monitor", 900.0f, 560.0f);
    }
    system_monitor_open_ = true;
    system_monitor_window_->setOpen(true);
}

void Desktop::closeSystemMonitor()
{
    system_monitor_open_ = false;
    if (system_monitor_window_) {
        system_monitor_window_->setOpen(false);
    }
}

void Desktop::launchTextEditor()
{
    if (!text_editor_window_) {
        text_editor_window_ = std::make_unique<TextEditorWindow>("Nebula Text Editor", 800.0f, 600.0f);
    }
    text_editor_open_ = true;
    text_editor_window_->setOpen(true);
}

void Desktop::openTextEditorAtPath(const std::string& path)
{
    if (!text_editor_window_) {
        text_editor_window_ = std::make_unique<TextEditorWindow>("Nebula Text Editor", 800.0f, 600.0f);
    }
    text_editor_open_ = true;
    text_editor_window_->setOpen(true);
    if (!path.empty()) {
        text_editor_window_->openFile(path);
    }
}

void Desktop::closeTextEditor()
{
    text_editor_open_ = false;
    if (text_editor_window_) {
        text_editor_window_->setOpen(false);
    }
}

void Desktop::launchCalculator()
{
    if (!calculator_window_) {
        calculator_window_ = std::make_unique<CalculatorWindow>("Nebula Calculator", 320.0f, 460.0f);
    }
    calculator_open_ = true;
    calculator_window_->setOpen(true);
}

void Desktop::closeCalculator()
{
    calculator_open_ = false;
    if (calculator_window_) {
        calculator_window_->setOpen(false);
    }
}

void Desktop::launchImageViewer()
{
    if (!image_viewer_window_) {
        image_viewer_window_ = std::make_unique<ImageViewerWindow>("Nebula Image Viewer", 900.0f, 650.0f);
    }
    image_viewer_open_ = true;
    image_viewer_window_->setOpen(true);
}

void Desktop::openImageViewerAtPath(const std::string& path)
{
    if (!image_viewer_window_) {
        image_viewer_window_ = std::make_unique<ImageViewerWindow>("Nebula Image Viewer", 900.0f, 650.0f);
    }
    image_viewer_open_ = true;
    image_viewer_window_->setOpen(true);
    if (!path.empty()) {
        image_viewer_window_->openImage(path);
    }
}

void Desktop::closeImageViewer()
{
    image_viewer_open_ = false;
    if (image_viewer_window_) {
        image_viewer_window_->setOpen(false);
    }
}

void Desktop::launchColorPicker()
{
    if (!color_picker_window_) {
        color_picker_window_ = std::make_unique<ColorPickerWindow>("Nebula Color Picker", 560.0f, 640.0f);
    }
    color_picker_open_ = true;
    color_picker_window_->setOpen(true);
}

void Desktop::closeColorPicker()
{
    color_picker_open_ = false;
    if (color_picker_window_) {
        color_picker_window_->setOpen(false);
    }
}

void Desktop::launchStorageManager()
{
    if (!storage_manager_window_) {
        storage_manager_window_ = std::make_unique<StorageManagerWindow>("Nebula Storage Manager", 960.0f, 620.0f);
        storage_manager_window_->setDesktop(this);
    }
    storage_manager_open_ = true;
    storage_manager_window_->setOpen(true);
}

void Desktop::closeStorageManager()
{
    storage_manager_open_ = false;
    if (storage_manager_window_) {
        storage_manager_window_->setOpen(false);
    }
}

void Desktop::render()
{
    ImVec2 displaySize = ImGui::GetIO().DisplaySize;
    ImDrawList* drawList = ImGui::GetBackgroundDrawList();
    if (drawList) {
        drawList->AddRectFilled(ImVec2(0.0f, 0.0f), displaySize, IM_COL32(7, 10, 17, 255));
        drawList->AddRectFilled(ImVec2(0.0f, displaySize.y - 42.0f), displaySize, IM_COL32(19, 31, 46, 255));
        drawList->AddRectFilled(ImVec2(0.0f, 0.0f), ImVec2(displaySize.x, displaySize.y - 42.0f), IM_COL32(10, 18, 30, 255));
    }

    ImGuiWindowFlags desktopFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoBackground;
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(displaySize);
    if (ImGui::Begin("Nebula Desktop", nullptr, desktopFlags)) {
        float taskbarY = displaySize.y - 42.0f;
        ImGui::SetCursorPosY(taskbarY);
        ImGui::BeginGroup();
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 6.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.17f, 0.47f, 0.83f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.25f, 0.58f, 0.93f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.12f, 0.35f, 0.68f, 1.0f));
        if (ImGui::Button("Nebula", ImVec2(0.0f, 30.0f))) {
            launchTerminal();
        }
        ImGui::PopStyleColor(3);

        ImGui::SameLine();
        if (ImGui::Button("Terminal", ImVec2(0.0f, 30.0f))) {
            launchTerminal();
        }
        ImGui::SameLine();
        if (ImGui::Button("File Manager", ImVec2(0.0f, 30.0f))) {
            launchFileManager();
        }
        ImGui::SameLine();
        if (ImGui::Button("Search", ImVec2(0.0f, 30.0f))) {
            launchSearch();
        }
        ImGui::SameLine();
        if (ImGui::Button("App Center", ImVec2(0.0f, 30.0f))) {
            launchAppCenter();
        }
        ImGui::SameLine();
        if (ImGui::Button("Settings", ImVec2(0.0f, 30.0f))) {
            launchSettings();
        }
        ImGui::SameLine();
        if (ImGui::Button("System Monitor", ImVec2(0.0f, 30.0f))) {
            launchSystemMonitor();
        }
        ImGui::SameLine();
        if (ImGui::Button("Text Editor", ImVec2(0.0f, 30.0f))) {
            launchTextEditor();
        }
        ImGui::SameLine();
        if (ImGui::Button("Calculator", ImVec2(0.0f, 30.0f))) {
            launchCalculator();
        }
        ImGui::SameLine();
        if (ImGui::Button("Image Viewer", ImVec2(0.0f, 30.0f))) {
            launchImageViewer();
        }
        ImGui::SameLine();
        if (ImGui::Button("Color Picker", ImVec2(0.0f, 30.0f))) {
            launchColorPicker();
        }
        ImGui::SameLine();
        if (ImGui::Button("Storage", ImVec2(0.0f, 30.0f))) {
            launchStorageManager();
        }
        ImGui::SameLine();
        if (ImGui::Button("Close Terminal", ImVec2(0.0f, 30.0f))) {
            closeTerminal();
        }
        ImGui::SameLine();
        if (ImGui::Button("Close File Manager", ImVec2(0.0f, 30.0f))) {
            closeFileManager();
        }
        ImGui::SameLine();
        if (ImGui::Button("Close Editor", ImVec2(0.0f, 30.0f))) {
            closeTextEditor();
        }
        ImGui::SameLine();
        if (ImGui::Button("Close Calc", ImVec2(0.0f, 30.0f))) {
            closeCalculator();
        }
        ImGui::SameLine();
        if (ImGui::Button("Close Viewer", ImVec2(0.0f, 30.0f))) {
            closeImageViewer();
        }
        ImGui::SameLine();
        ImGui::SetCursorPosX(displaySize.x - 110.0f);
        ImGui::TextUnformatted("12:00");
        ImGui::PopStyleVar(3);
        ImGui::EndGroup();

        ImGui::SetCursorPos(ImVec2(24.0f, 24.0f));
        Panel panel("System");
        panel.render();
        ImGui::SetCursorPos(ImVec2(24.0f, 170.0f));
        if (ImGui::BeginChild("DesktopStatus", ImVec2(320.0f, 160.0f), true)) {
            ImGui::TextUnformatted("NebulaOS Desktop");
            ImGui::Separator();
            ImGui::TextUnformatted("Renderer: SDL2/OpenGL");
            ImGui::TextUnformatted("Backend: NebulaUI -> Dear ImGui");
            ImGui::TextUnformatted("Mode: host-side prototype");
        }
        ImGui::EndChild();
    }
    ImGui::End();

    if (terminal_window_ && terminal_open_) {
        terminal_window_->render();
    }

    if (file_manager_window_ && file_manager_open_) {
        file_manager_window_->render();
    }

    if (search_window_ && search_open_) {
        search_window_->render();
    }

    if (app_center_window_ && app_center_open_) {
        app_center_window_->render();
    }

    if (settings_window_ && settings_open_) {
        settings_window_->render();
    }

    if (system_monitor_window_ && system_monitor_open_) {
        system_monitor_window_->render();
    }

    if (text_editor_window_ && text_editor_open_) {
        text_editor_window_->render();
    }

    if (calculator_window_ && calculator_open_) {
        calculator_window_->render();
    }

    if (image_viewer_window_ && image_viewer_open_) {
        image_viewer_window_->render();
    }

    if (color_picker_window_ && color_picker_open_) {
        color_picker_window_->render();
    }

    if (storage_manager_window_ && storage_manager_open_) {
        storage_manager_window_->render();
    }

    for (auto& window : windows_) {
        if (window && window->isOpen()) {
            window->render();
        }
    }
}

} // namespace nebula
