#pragma once

#include <string>
#include <vector>

#include "imgui.h"
#include "nebula/ui.hpp"

namespace nebula {

class TerminalWindow : public Window {
public:
    TerminalWindow(std::string title = "Nebula Terminal", float w = 760.0f, float h = 420.0f);
    ~TerminalWindow() override = default;

    void render() override;

    void setOpen(bool open);
    bool isOpen() const;

private:
    void appendLine(const std::string& text);
    void executeCommand(const std::string& command);
    void clearTerminal();
    void handleInputNavigation();
    void setFocus();

    std::vector<std::string> output_;
    std::vector<std::string> history_;
    struct AnimatedLine {
        std::string full;
        size_t visible = 0;
        double last_time = 0.0; // ImGui::GetTime()
        double char_delay = 0.02; // seconds per char
    };
    std::vector<AnimatedLine> animated_lines_;
    bool animate_output_ = true;
    // Window open/close animation state
    float open_progress_ = 0.0f; // 0.0 closed, 1.0 open
    bool opening_ = false;
    bool closing_ = false;
    float open_speed_ = 3.5f; // progress units per second
    char input_[256] = {};
    int history_index_ = -1;
    bool scroll_to_bottom_ = true;
    bool first_render_ = true;
    std::string current_directory_;
};

} // namespace nebula
