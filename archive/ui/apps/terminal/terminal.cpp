#include "apps/terminal/terminal.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <sstream>
#include <filesystem>
#include <cstdlib>

#include "nebula/sys/filesystem.hpp"
#include "nebula/sys/terminal.hpp"

namespace nebula {

namespace {

std::string trimCommand(const std::string& value)
{
    const auto begin = value.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return "";
    }

    const auto end = value.find_last_not_of(" \t\r\n");
    return value.substr(begin, end - begin + 1);
}

// Parse a command line into argv-style vector, handling quotes
static std::vector<std::string> parseArgs(const std::string &s)
{
    std::vector<std::string> out;
    std::string cur;
    bool in_single = false, in_double = false;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '\'' && !in_double) { in_single = !in_single; continue; }
        if (c == '"' && !in_single) { in_double = !in_double; continue; }
        if (!in_single && !in_double && std::isspace(static_cast<unsigned char>(c))) {
            if (!cur.empty()) { out.push_back(cur); cur.clear(); }
        } else {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

} // namespace

// Resolve a target path to an absolute, normalized path.
// Supports: absolute paths, relative paths (relative to cwd), and ~ expansion.
static std::string normalizePathForTerminal(const std::string& target, const std::string& cwd)
{
    if (target.empty()) {
        return cwd.empty() ? std::string("/") : cwd;
    }

    std::string t = target;
    // Expand ~ to HOME
    if (!t.empty() && t[0] == '~') {
        const char* home = std::getenv("HOME");
        if (home != nullptr) {
            if (t.size() == 1) {
                t = std::string(home);
            } else if (t[1] == '/') {
                t = std::string(home) + t.substr(1);
            } else {
                // ~user not supported; strip leading ~
                t = t.substr(1);
            }
        } else {
            // No HOME available; strip ~
            t = (t.size() > 1 && t[1] == '/') ? t.substr(1) : std::string(".");
        }
    }

    std::filesystem::path p(t);
    if (p.is_absolute()) {
        p = p.lexically_normal();
        return p.string();
    }

    std::filesystem::path base = cwd.empty() ? std::filesystem::path("/") : std::filesystem::path(cwd);
    p = base / p;
    p = p.lexically_normal();
    return p.string();
}

// Return prefix (everything before the last token) and the token to complete.
static std::pair<std::string, std::string> splitForAutocomplete(const std::string& input)
{
    size_t pos = input.find_last_of(' ');
    if (pos == std::string::npos) {
        return {std::string(), input};
    }
    std::string prefix = input.substr(0, pos + 1); // include the space
    std::string token = input.substr(pos + 1);
    return {prefix, token};
}

// List of built-in commands to offer for completion.
static const std::vector<std::string> kBuiltinCommands = {
    "help","clear","echo","neofetch","pwd","ls","cd","mkdir","touch","rm","mv","cp","write","cat"
};

TerminalWindow::TerminalWindow(std::string title, float w, float h)
    : Window(std::move(title), w, h)
{
    appendLine("NebulaOS System Console");
    appendLine("Type 'help' for available commands.");
    appendLine("");
    // Initialize current directory from system
    std::string cwd;
    if (nebula::sys::filesystem::currentDirectory(cwd)) {
        current_directory_ = cwd;
    } else {
        current_directory_ = "/";
    }
    // Load history from file
    const char* home = std::getenv("HOME");
    if (home) {
        std::string histPath = normalizePathForTerminal(std::string("~/.nebula_history"), current_directory_);
        std::string content;
        if (nebula::sys::filesystem::readFile(histPath, content)) {
            std::istringstream ss(content);
            std::string line;
            while (std::getline(ss, line)) {
                if (!line.empty()) history_.push_back(line);
            }
        }
    }
}

void TerminalWindow::setOpen(bool open)
{
    if (open && !open_) {
        // start opening animation
        open_ = true;
        opening_ = true;
        closing_ = false;
        open_progress_ = 0.0f;
        first_render_ = true;
    } else if (!open && open_) {
        // start closing animation
        closing_ = true;
        opening_ = false;
    }
}

bool TerminalWindow::isOpen() const
{
    return open_;
}

void TerminalWindow::appendLine(const std::string& text)
{
    if (animate_output_) {
        AnimatedLine a;
        a.full = text;
        a.visible = 0;
        a.last_time = ImGui::GetTime();
        a.char_delay = 0.015; // slightly faster
        animated_lines_.push_back(std::move(a));
    } else {
        output_.push_back(text);
    }
    scroll_to_bottom_ = true;
}

void TerminalWindow::clearTerminal()
{
    output_.clear();
    appendLine("Terminal cleared.");
    appendLine("");
}

void TerminalWindow::handleInputNavigation()
{
    if (history_.empty()) {
        return;
    }

    if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) {
        if (history_index_ < static_cast<int>(history_.size()) - 1) {
            ++history_index_;
            std::strncpy(input_, history_[history_.size() - 1 - history_index_].c_str(), sizeof(input_) - 1);
            input_[sizeof(input_) - 1] = '\0';
        }
    } else if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) {
        if (history_index_ > 0) {
            --history_index_;
            std::strncpy(input_, history_[history_.size() - 1 - history_index_].c_str(), sizeof(input_) - 1);
            input_[sizeof(input_) - 1] = '\0';
        } else {
            history_index_ = -1;
            input_[0] = '\0';
        }
    }
}

void TerminalWindow::setFocus()
{
    if (first_render_) {
        ImGui::SetKeyboardFocusHere(-1);
        first_render_ = false;
    }
}

void TerminalWindow::executeCommand(const std::string& command)
{
    std::string trimmed = trimCommand(command);
    if (trimmed.empty()) {
        return;
    }

    history_.push_back(trimmed);
    history_index_ = -1;
    if (std::getenv("HOME") != nullptr) {
        std::string histPath = normalizePathForTerminal(std::string("~/.nebula_history"), current_directory_);
        std::string out;
        for (const auto& h : history_) {
            out += h + "\n";
        }
        nebula::sys::filesystem::writeFile(histPath, out);
    }

    appendLine("nebula@system:~$ " + trimmed);

    std::vector<std::string> argv = parseArgs(trimmed);
    if (argv.empty()) {
        return;
    }

    const std::string action = argv[0];

    if (action == "help") {
        appendLine("Available commands: help, clear, echo, neofetch, pwd, ls, cd, mkdir, touch, rm, mv, cp, write, cat");
        return;
    }

    if (action == "clear") {
        output_.clear();
        appendLine("Terminal cleared.");
        return;
    }

    if (action == "pwd") {
        appendLine(current_directory_);
        return;
    }

    if (action == "ls") {
        std::string target = (argv.size() > 1) ? normalizePathForTerminal(argv[1], current_directory_) : current_directory_;
        std::vector<std::string> entries;
        auto st = nebula::sys::filesystem::listDirectory(target, entries);
        if (!st) {
            appendLine("ls: " + st.message);
            return;
        }
        for (const auto& name : entries) {
            std::string full = target;
            if (!full.empty() && full.back() != '/') {
                full += '/';
            }
            full += name;
            nebula::sys::filesystem::FileInfo info;
            auto infoStatus = nebula::sys::filesystem::stat(full, info);
            if (infoStatus && info.is_directory) {
                appendLine(name + "/");
            } else {
                appendLine(name);
            }
        }
        return;
    }

    if (action == "cd") {
        std::string raw = (argv.size() > 1) ? argv[1] : std::string("/");
        std::string target = normalizePathForTerminal(raw, current_directory_);
        nebula::sys::filesystem::FileInfo info;
        auto st = nebula::sys::filesystem::stat(target, info);
        if (!st) {
            appendLine("cd: " + st.message);
            return;
        }
        if (!info.is_directory) {
            appendLine("cd: not a directory");
            return;
        }
        current_directory_ = target;
        appendLine("cwd -> " + current_directory_);
        return;
    }

    if (action == "mkdir") {
        if (argv.size() < 2) {
            appendLine("mkdir: missing operand");
            return;
        }
        std::string target = normalizePathForTerminal(argv[1], current_directory_);
        auto st = nebula::sys::filesystem::createDirectory(target);
        if (!st) {
            appendLine("mkdir: " + st.message);
        }
        return;
    }

    if (action == "touch") {
        if (argv.size() < 2) {
            appendLine("touch: missing file operand");
            return;
        }
        std::string target = normalizePathForTerminal(argv[1], current_directory_);
        auto st = nebula::sys::filesystem::createFile(target);
        if (!st) {
            appendLine("touch: " + st.message);
        }
        return;
    }

    if (action == "rm") {
        if (argv.size() < 2) {
            appendLine("rm: usage: rm <path>");
            return;
        }
        std::string target = normalizePathForTerminal(argv[1], current_directory_);
        auto st = nebula::sys::filesystem::remove(target);
        if (!st) {
            appendLine("rm: " + st.message);
        }
        return;
    }

    if (action == "mv") {
        if (argv.size() < 3) {
            appendLine("mv: usage: mv <source> <destination>");
            return;
        }
        std::string source = normalizePathForTerminal(argv[1], current_directory_);
        std::string destination = normalizePathForTerminal(argv[2], current_directory_);
        auto st = nebula::sys::filesystem::move(source, destination);
        if (!st) {
            appendLine("mv: " + st.message);
        }
        return;
    }

    if (action == "cp") {
        if (argv.size() < 3) {
            appendLine("cp: usage: cp <source> <destination>");
            return;
        }
        std::string source = normalizePathForTerminal(argv[1], current_directory_);
        std::string destination = normalizePathForTerminal(argv[2], current_directory_);
        auto st = nebula::sys::filesystem::copy(source, destination);
        if (!st) {
            appendLine("cp: " + st.message);
        }
        return;
    }

    if (action == "write") {
        if (argv.size() < 3) {
            appendLine("write: usage: write <file> <text>");
            return;
        }
        std::string target = normalizePathForTerminal(argv[1], current_directory_);
        // Join remaining argv elements as the content. parseArgs preserves quoted tokens.
        std::string content;
        for (size_t i = 2; i < argv.size(); ++i) {
            if (i > 2) content += ' ';
            content += argv[i];
        }
        auto st = nebula::sys::filesystem::writeFile(target, content);
        if (!st) {
            appendLine("write: " + st.message);
        }
        return;
    }

    if (action == "cat") {
        if (argv.size() < 2) {
            appendLine("cat: missing file operand");
            return;
        }
        std::string target = normalizePathForTerminal(argv[1], current_directory_);
        nebula::sys::filesystem::FileInfo info;
        auto st = nebula::sys::filesystem::stat(target, info);
        if (!st) {
            appendLine("cat: " + st.message);
            return;
        }
        if (info.is_directory) {
            appendLine("cat: " + target + ": Is a directory");
            return;
        }

        std::string content;
        auto readStatus = nebula::sys::filesystem::readFile(target, content);
        if (!readStatus) {
            appendLine("cat: " + readStatus.message);
            return;
        }

        std::istringstream ss(content);
        std::string line;
        while (std::getline(ss, line)) {
            appendLine(line);
        }
        return;
    }

    std::vector<std::string> out;
    auto st = nebula::sys::terminal::dispatchCommand(trimmed, out);
    if (st) {
        for (const auto& line : out) {
            appendLine(line);
        }
    } else {
        appendLine("Unknown command. Type 'help' for available commands.");
    }
}

void TerminalWindow::render()
{
    if (!open_) {
        return;
    }

    // Advance open/close animation progress
    float dt = ImGui::GetIO().DeltaTime;
    if (opening_) {
        open_progress_ += dt * open_speed_;
        if (open_progress_ >= 1.0f) {
            open_progress_ = 1.0f;
            opening_ = false;
        }
    } else if (closing_) {
        open_progress_ -= dt * open_speed_;
        if (open_progress_ <= 0.0f) {
            open_progress_ = 0.0f;
            closing_ = false;
            open_ = false; // actually close
        }
    } else {
        if (open_progress_ < 1.0f) open_progress_ = 1.0f;
    }

    // Apply animated size and alpha
    ImVec2 animSize = ImVec2(size_.x * open_progress_, size_.y * open_progress_);
    ImGui::SetNextWindowSize(animSize, ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, open_progress_);
    if (ImGui::Begin(title_.c_str(), &open_)) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.08f, 0.12f, 0.18f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.11f, 0.16f, 0.24f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.15f, 0.20f, 0.29f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.16f, 0.22f, 0.31f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.31f, 0.62f, 0.98f, 0.45f));

        ImGui::TextColored(ImVec4(0.56f, 0.86f, 1.0f, 1.0f), "NebulaOS Terminal");
        ImGui::Separator();

        const float outputHeight = ImGui::GetContentRegionAvail().y - 36.0f;
        if (ImGui::BeginChild("TerminalOutput", ImVec2(0.0f, outputHeight), true, ImGuiWindowFlags_HorizontalScrollbar)) {
            for (const auto& line : output_) {
                ImGui::TextUnformatted(line.c_str());
            }

            // Render animated lines and advance their visible count
            double now = ImGui::GetTime();
            std::vector<size_t> finished;
            for (size_t i = 0; i < animated_lines_.size(); ++i) {
                auto &a = animated_lines_[i];
                if (a.visible < a.full.size()) {
                    double elapsed = now - a.last_time;
                    size_t advance = static_cast<size_t>(elapsed / a.char_delay);
                    if (advance > 0) {
                        a.visible = std::min(a.full.size(), a.visible + advance);
                        a.last_time = now;
                    }
                }
                std::string disp = a.full.substr(0, a.visible);
                ImGui::TextUnformatted(disp.c_str());
                if (a.visible >= a.full.size()) {
                    // mark finished
                    finished.push_back(i);
                }
            }
            // Move finished animated lines into output_
            if (!finished.empty()) {
            
                // remove in reverse order to keep indices valid
                for (auto it = finished.rbegin(); it != finished.rend(); ++it) {
                    output_.push_back(animated_lines_[*it].full);
                    animated_lines_.erase(animated_lines_.begin() + *it);
                }
            }
            if (scroll_to_bottom_) {
                ImGui::SetScrollHereY(1.0f);
                scroll_to_bottom_ = false;
            }
        }
        ImGui::EndChild();

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.41f, 0.83f, 0.72f, 1.0f), "nebula@system:~$");
        ImGui::SameLine();
        ImGui::PushItemWidth(-1.0f);

        bool enterPressed = false;
        const auto inputFlags = ImGuiInputTextFlags_EnterReturnsTrue |
            ImGuiInputTextFlags_AutoSelectAll |
            ImGuiInputTextFlags_EscapeClearsAll;

        if (ImGui::InputText("##TerminalInput", input_, sizeof(input_), inputFlags)) {
            enterPressed = true;
        }

        // Autocomplete on Tab
        if (ImGui::IsItemFocused() && ImGui::IsKeyPressed(ImGuiKey_Tab)) {
            std::string cur = input_;
            auto [prefix, token] = splitForAutocomplete(cur);

            std::vector<std::string> matches;

            // If token contains a slash, treat as path completion.
            if (token.find('/') != std::string::npos || (!token.empty() && (token[0] == '.' || token[0] == '~' || token[0] == '/'))) {
                // Determine directory portion and the base part to match
                size_t slashPos = token.find_last_of('/');
                std::string dirPart = (slashPos == std::string::npos) ? std::string() : token.substr(0, slashPos);
                std::string base = (slashPos == std::string::npos) ? token : token.substr(slashPos + 1);

                std::string listDir;
                if (dirPart.empty()) {
                    listDir = current_directory_;
                } else {
                    listDir = normalizePathForTerminal(dirPart, current_directory_);
                }

                std::vector<std::string> entries;
                auto st = nebula::sys::filesystem::listDirectory(listDir, entries);
                if (st) {
                    for (const auto& e : entries) {
                        if (e.rfind(base, 0) == 0) {
                            matches.push_back(e);
                        }
                    }
                }

                if (matches.size() == 1) {
                    // Single match: complete
                    std::string candidate = matches[0];
                    // Check if directory to append '/'
                    std::string fullPath = listDir;
                    if (!fullPath.empty() && fullPath.back() != '/') fullPath += '/';
                    fullPath += candidate;
                    nebula::sys::filesystem::FileInfo finfo;
                    if (nebula::sys::filesystem::stat(fullPath, finfo) && finfo.is_directory) {
                        candidate += '/';
                    }
                    std::string newToken = (dirPart.empty() ? std::string() : (dirPart + "/")) + candidate;
                    std::string out = prefix + newToken;
                    std::strncpy(input_, out.c_str(), sizeof(input_) - 1);
                    input_[sizeof(input_) - 1] = '\0';
                } else if (!matches.empty()) {
                    // Multiple matches: show suggestions
                    appendLine("Available completions:");
                    std::string line;
                    for (const auto& m : matches) {
                        appendLine("  " + m);
                    }
                }
            } else {
                // Complete builtin commands when token is the first token (no leading prefix)
                if (prefix.empty()) {
                    for (const auto& cmd : kBuiltinCommands) {
                        if (cmd.rfind(token, 0) == 0) matches.push_back(cmd);
                    }
                    if (matches.size() == 1) {
                        std::string out = matches[0] + " ";
                        std::strncpy(input_, out.c_str(), sizeof(input_) - 1);
                        input_[sizeof(input_) - 1] = '\0';
                    } else if (!matches.empty()) {
                        appendLine("Commands:");
                        for (const auto& m : matches) appendLine("  " + m);
                    }
                }
            }
        }

        handleInputNavigation();

        if (ImGui::IsItemFocused() && ImGui::IsKeyPressed(ImGuiKey_C) && ImGui::GetIO().KeyCtrl) {
            input_[0] = '\0';
            appendLine("^C");
        }

        if (ImGui::IsItemFocused() && ImGui::IsKeyPressed(ImGuiKey_L) && ImGui::GetIO().KeyCtrl) {
            clearTerminal();
            input_[0] = '\0';
        }

        std::string typedInput = input_;
        if (enterPressed && !typedInput.empty()) {
            executeCommand(typedInput);
            input_[0] = '\0';
        }

        setFocus();
        ImGui::PopItemWidth();
        ImGui::PopStyleColor(5);
        ImGui::PopStyleVar(2); // WindowPadding + Alpha
    }
    ImGui::End();
}

} // namespace nebula
