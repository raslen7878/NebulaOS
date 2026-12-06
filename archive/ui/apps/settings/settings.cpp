#include "apps/settings/settings.hpp"

#include <sstream>
#include <vector>

#include "nebula/sys/system.hpp"
#include "nebula/sys/memory.hpp"
#include "nebula/sys/process.hpp"
#include "nebula/sys/filesystem.hpp"
#include "nebula/sys/internal/backend.hpp"
#include "nebula/ui.hpp"

#if defined(__has_include)
#  if __has_include(<SDL2/SDL.h>)
#    include <SDL2/SDL.h>
#    define NEBULA_HAVE_SDL 1
#  endif
#endif

namespace nebula {

SettingsWindow::SettingsWindow(std::string title, float w, float h)
    : Window(std::move(title), w, h)
{
}

void SettingsWindow::setOpen(bool open)
{
    open_ = open;
}

bool SettingsWindow::isOpen() const
{
    return open_;
}

static void renderSidebar(SettingsWindow::Category& current)
{
    ImGui::BeginChild("sidebar", ImVec2(200.0f, 0.0f), true);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 10.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
    ImGui::TextColored(nebula::ui::theme::current().accent, "Settings");
    ImGui::Separator();
    if (ImGui::Selectable("Display", current == SettingsWindow::Category::Display)) {
        current = SettingsWindow::Category::Display;
    }
    if (ImGui::Selectable("Appearance", current == SettingsWindow::Category::Appearance)) {
        current = SettingsWindow::Category::Appearance;
    }
    if (ImGui::Selectable("Keyboard", current == SettingsWindow::Category::Keyboard)) {
        current = SettingsWindow::Category::Keyboard;
    }
    if (ImGui::Selectable("Mouse", current == SettingsWindow::Category::Mouse)) {
        current = SettingsWindow::Category::Mouse;
    }
    if (ImGui::Selectable("System Information", current == SettingsWindow::Category::SystemInformation)) {
        current = SettingsWindow::Category::SystemInformation;
    }
    if (ImGui::Selectable("Storage", current == SettingsWindow::Category::Storage)) {
        current = SettingsWindow::Category::Storage;
    }
    if (ImGui::Selectable("Developer", current == SettingsWindow::Category::Developer)) {
        current = SettingsWindow::Category::Developer;
    }
    ImGui::PopStyleVar(2);
    ImGui::EndChild();
}

void SettingsWindow::render()
{
    if (!open_) return;

    ImGui::SetNextWindowSize(size_, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(title_.c_str(), &open_)) {
        ImGui::End();
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 6));
    ImGui::Columns(2, "settings_columns");
    ImGui::SetColumnWidth(0, 220.0f);

    // Sidebar
    renderSidebar(current_category_);

    ImGui::NextColumn();

    // Main content
    switch (current_category_) {
    case Category::Display:
        renderDisplayPage();
        break;
    case Category::Appearance:
        renderAppearancePage();
        break;
    case Category::Keyboard:
        renderKeyboardPage();
        break;
    case Category::Mouse:
        renderMousePage();
        break;
    case Category::SystemInformation:
        renderSystemInformationPage();
        break;
    case Category::Storage:
        renderStoragePage();
        break;
    case Category::Developer:
        renderDeveloperPage();
        break;
    }

    ImGui::Columns(1);
    ImGui::PopStyleVar();

    ImGui::End();
}

// --- Modular render implementations ---

void SettingsWindow::renderDisplayPage()
{
    ImVec2 display = ImGui::GetIO().DisplaySize;
    nebula::ui::style::sectionHeader("Display");
    ImGui::Text("Current resolution: %.0f x %.0f", display.x, display.y);
    ImGui::Spacing();
    ImGui::Text("Resolution change: unavailable (backend does not support runtime change)");
    ImGui::Spacing();

    // Renderer/backend information via ImGui IO and internal backend
    ImGui::Text("Renderer: %s", ImGui::GetIO().BackendRendererName ? ImGui::GetIO().BackendRendererName : "Unknown");
    ImGui::Text("Platform backend: %s", ImGui::GetIO().BackendPlatformName ? ImGui::GetIO().BackendPlatformName : "Unknown");

#if defined(NEBULA_HAVE_SDL)
    int swap = SDL_GL_GetSwapInterval();
    if (swap == 1) {
        ImGui::Text("VSync: enabled");
    } else if (swap == 0) {
        ImGui::Text("VSync: disabled");
    } else {
        ImGui::Text("VSync: unknown (SDL returned %d)", swap);
    }
#else
    ImGui::Text("VSync: Not available (SDL not present)");
#endif

    ImGui::Spacing();
    ImGui::Text("UI scale: %.2f", ImGui::GetIO().FontGlobalScale);

    ImGui::Spacing();
    ImGui::TextDisabled("Fullscreen/resolution controls are unavailable in this backend.");
}

void SettingsWindow::renderAppearancePage()
{
    nebula::ui::style::sectionHeader("Appearance");

    // Theme info
    ImGui::Text("Theme: NebulaOS");
    ImGui::Spacing();

    // Dark theme heuristic
    ImVec4 bg = ImGui::GetStyle().Colors[ImGuiCol_WindowBg];
    float brightness = (bg.x + bg.y + bg.z) / 3.0f;
    ImGui::Text("Dark theme enabled: %s", brightness < 0.5f ? "Yes" : "No");
    ImGui::Spacing();

    // UI scale control (runtime only)
    ImGui::Text("UI scale:");
    float scale = ImGui::GetIO().FontGlobalScale;
    if (ImGui::SliderFloat("Scale", &scale, 0.5f, 2.0f, "%.2f")) {
        ImGui::GetIO().FontGlobalScale = scale;
    }

    ImGui::Spacing();
    ImGui::Text("Accent color:");
    nebula::Theme& t = nebula::ui::theme::current();
    ImGui::SameLine();
    ImGui::ColorButton("accent_preview", t.accent, ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoInputs, ImVec2(24, 24));
    ImGui::Spacing();
    if (ImGui::RadioButton("Cyan", t.accent.x == 0.27f && t.accent.y == 0.63f)) {
        t.accent = ImVec4(0.27f, 0.63f, 1.00f, 1.00f);
        nebula::ui::applyTheme(t);
    }
    if (ImGui::RadioButton("Pink", t.accent.x == 0.95f && t.accent.y == 0.40f)) {
        t.accent = ImVec4(0.95f, 0.40f, 0.76f, 1.00f);
        nebula::ui::applyTheme(t);
    }
    if (ImGui::RadioButton("Purple", t.accent.x == 0.65f && t.accent.y == 0.40f)) {
        t.accent = ImVec4(0.65f, 0.40f, 0.88f, 1.00f);
        nebula::ui::applyTheme(t);
    }
    if (ImGui::RadioButton("Neutral", t.accent.x == 0.6f && t.accent.y == 0.6f)) {
        t.accent = ImVec4(0.6f, 0.6f, 0.68f, 1.00f);
        nebula::ui::applyTheme(t);
    }

    ImGui::Spacing();
    ImGui::TextDisabled("Note: appearance changes are runtime-only in V1.5.");
}

void SettingsWindow::renderKeyboardPage()
{
    nebula::ui::style::sectionHeader("Keyboard");
    ImGui::TextDisabled("Keyboard configuration is read-only in this demo.");
    ImGui::Spacing();
    ImGui::Text("Layout: Not available");
    ImGui::Text("Repeat rate: Not available");
}

void SettingsWindow::renderMousePage()
{
    nebula::ui::style::sectionHeader("Mouse");
    ImGui::TextDisabled("Mouse configuration is read-only in this demo.");
    ImGui::Spacing();
    ImGui::Text("Pointer speed: Not available");
    ImGui::Text("Acceleration: Not available");
}

void SettingsWindow::renderSystemInformationPage()
{
    nebula::ui::style::sectionHeader("System Information");

    nebula::sys::system::SystemInfo info;
    if (nebula::sys::system::info(info)) {
        ImGui::Text("OS Name: %s", info.os_name.c_str());
        ImGui::Text("Kernel: %s", info.kernel_name.c_str());
        ImGui::Text("Architecture: %s", info.architecture.c_str());
        ImGui::Text("Hostname: %s", info.hostname.c_str());
        ImGui::Text("Host mode: %s", info.host_mode ? "Yes" : "No");
    } else {
        ImGui::TextDisabled("OS information: Not available");
    }

    nebula::sys::memory::MemoryInfo mem;
    if (nebula::sys::memory::info(mem)) {
        ImGui::Text("Total RAM: %llu MB", static_cast<unsigned long long>(mem.total_bytes / (1024 * 1024)));
        ImGui::Text("Available RAM: %llu MB", static_cast<unsigned long long>(mem.available_bytes / (1024 * 1024)));
        ImGui::Text("Used RAM: %llu MB", static_cast<unsigned long long>(mem.used_bytes / (1024 * 1024)));
    } else {
        ImGui::TextDisabled("Memory information: Not available");
    }

    // Uptime via time::now if available
    nebula::sys::time::TimeInfo tinfo;
    if (nebula::sys::time::now(tinfo)) {
        ImGui::Text("Uptime (seconds since epoch): %llu", static_cast<unsigned long long>(tinfo.seconds));
    } else {
        ImGui::TextDisabled("Uptime: Not available");
    }

    std::string cwd;
    if (nebula::sys::filesystem::currentDirectory(cwd)) {
        ImGui::Text("Current working directory: %s", cwd.c_str());
    } else {
        ImGui::TextDisabled("Current working directory: Not available");
    }

    // Backend type detection via dynamic cast
    auto& backend = nebula::sys::internal::backend();
    const char* backendType = "Unknown";
    if (dynamic_cast<nebula::sys::internal::HostBackend*>(&backend)) {
        backendType = "HostBackend";
    } else if (dynamic_cast<nebula::sys::internal::NebulaOSBackend*>(&backend)) {
        backendType = "NebulaOSBackend";
    }
    ImGui::Text("Backend: %s", backendType);

    ImGui::Text("Renderer: %s", ImGui::GetIO().BackendRendererName ? ImGui::GetIO().BackendRendererName : "Unknown");
}

void SettingsWindow::renderStoragePage()
{
    nebula::ui::style::sectionHeader("Storage");

    std::string cwd;
    if (nebula::sys::filesystem::currentDirectory(cwd)) {
        ImGui::Text("Current path: %s", cwd.c_str());
    } else {
        ImGui::TextDisabled("Current path: Not available");
    }

    ImGui::Spacing();
    ImGui::TextDisabled("Total storage: Not available (filesystem API does not expose disk usage)");
    ImGui::TextDisabled("Available storage: Not available (filesystem API does not expose disk usage)");
    ImGui::TextDisabled("Used storage: Not available (filesystem API does not expose disk usage)");
    ImGui::TextDisabled("Filesystem type: Not available");
}

void SettingsWindow::renderDeveloperPage()
{
    nebula::ui::style::sectionHeader("Developer");

    // Check availability of subsystems via small probes
    nebula::sys::system::SystemInfo sinfo;
    bool system_ok = static_cast<bool>(nebula::sys::system::info(sinfo));
    ImGui::Text("System API: %s", system_ok ? "Available" : "Unavailable");

    nebula::sys::memory::MemoryInfo minfo;
    bool memory_ok = static_cast<bool>(nebula::sys::memory::info(minfo));
    ImGui::Text("Memory API: %s", memory_ok ? "Available" : "Unavailable");

    std::string cwd;
    bool fs_ok = static_cast<bool>(nebula::sys::filesystem::currentDirectory(cwd));
    ImGui::Text("Filesystem API: %s", fs_ok ? "Available" : "Unavailable");

    nebula::sys::process::ProcessInfo pinfo;
    bool process_ok = static_cast<bool>(nebula::sys::process::currentProcess(pinfo));
    ImGui::Text("Process API: %s", process_ok ? "Available" : "Unavailable");

    // Terminal API probe (non-destructive): dispatch 'neofetch' if available
    std::vector<std::string> out;
    bool terminal_ok = static_cast<bool>(nebula::sys::terminal::dispatchCommand(std::string("neofetch"), out));
    ImGui::Text("Terminal API: %s", terminal_ok ? "Available" : "Unavailable");

    // Backend and renderer
    auto& backend = nebula::sys::internal::backend();
    const char* backendType = "Unknown";
    if (dynamic_cast<nebula::sys::internal::HostBackend*>(&backend)) {
        backendType = "HostBackend";
    } else if (dynamic_cast<nebula::sys::internal::NebulaOSBackend*>(&backend)) {
        backendType = "NebulaOSBackend";
    }
    ImGui::Text("Backend: %s", backendType);
    ImGui::Text("Renderer: %s", ImGui::GetIO().BackendRendererName ? ImGui::GetIO().BackendRendererName : "Unknown");

    // Build / debug info placeholders
    ImGui::Spacing();
    ImGui::TextDisabled("Build info: not embedded in this demo");
    ImGui::TextDisabled("UI version: not available");
}

} // namespace nebula
