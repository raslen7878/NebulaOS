#pragma once

#include <string>

#include "imgui.h"
#include "nebula/ui.hpp"
#include "nebula/sys/filesystem.hpp"

namespace nebula {

class TextEditorWindow : public Window {
public:
    TextEditorWindow(std::string title = "Nebula Text Editor", float w = 800.0f, float h = 600.0f);
    ~TextEditorWindow() override = default;

    void render() override;

    void setOpen(bool open);
    bool isOpen() const;

    // Allows other windows (e.g. the File Manager) to ask the editor to
    // open a specific file, handling any unsaved-changes prompt first.
    void openFile(const std::string& path);

private:
    enum class PendingAction {
        None,
        New,
        Open,
        Close
    };

    void renderMenuBar();
    void renderEditor();
    void renderStatusBar();
    void renderOpenDialog();
    void renderSaveAsDialog();
    void renderUnsavedChangesDialog();

    void requestNewFile();
    void requestOpenFile();
    void requestClose();

    void doNewFile();
    void doLoadFile(const std::string& path);
    void doSaveFile();
    void doSaveFileAs(const std::string& path);

    // Sets the status message and timestamps it so renderToast() can
    // animate it in and back out.
    void setStatus(const std::string& message, bool isError = false);
    void renderToast();

    static int inputTextResizeCallback(ImGuiInputTextCallbackData* data);

    std::string current_path_;
    std::string content_;
    bool has_unsaved_changes_ = false;
    bool is_untitled_ = true;
    std::string status_message_;

    // --- animation state ---
    double status_message_time_ = -1000.0; // ImGui::GetTime() when the toast was raised
    bool status_is_error_ = false;
    double open_time_ = 0.0;               // ImGui::GetTime() when the window was last opened, for fade-in

    bool show_open_dialog_ = false;
    bool show_save_as_dialog_ = false;
    bool show_unsaved_dialog_ = false;

    char open_path_buffer_[512] = {};
    char save_path_buffer_[512] = {};

    PendingAction pending_action_ = PendingAction::None;
    std::string pending_open_path_;
};

} // namespace nebula
