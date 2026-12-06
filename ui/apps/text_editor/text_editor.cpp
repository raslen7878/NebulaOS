#include "apps/text_editor/text_editor.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace nebula {

namespace {

std::string getFilename(const std::string& path)
{
    if (path.empty()) {
        return "Untitled";
    }
    size_t lastSlash = path.find_last_of('/');
    if (lastSlash == std::string::npos) {
        return path;
    }
    return path.substr(lastSlash + 1);
}

float clamp01(float v)
{
    return std::min(1.0f, std::max(0.0f, v));
}

} // namespace

TextEditorWindow::TextEditorWindow(std::string title, float w, float h)
    : Window(std::move(title), w, h)
{
    doNewFile();
    open_time_ = ImGui::GetTime();
}

void TextEditorWindow::setOpen(bool open)
{
    if (open && !open_) {
        // Freshly opened (or reopened) -> restart the fade-in animation.
        open_time_ = ImGui::GetTime();
    }
    open_ = open;
}

bool TextEditorWindow::isOpen() const
{
    return open_;
}

// Called by e.g. the File Manager to open a specific file in this editor.
void TextEditorWindow::openFile(const std::string& path)
{
    open_ = true;

    if (has_unsaved_changes_) {
        pending_action_ = PendingAction::Open;
        pending_open_path_ = path;
        show_unsaved_dialog_ = true;
        return;
    }

    doLoadFile(path);
}

void TextEditorWindow::setStatus(const std::string& message, bool isError)
{
    status_message_ = message;
    status_is_error_ = isError;
    status_message_time_ = ImGui::GetTime();
}

int TextEditorWindow::inputTextResizeCallback(ImGuiInputTextCallbackData* data)
{
    if (data->EventFlag == ImGuiInputTextFlags_CallbackResize) {
        std::string* str = static_cast<std::string*>(data->UserData);
        str->resize(static_cast<size_t>(data->BufTextLen));
        data->Buf = str->data();
    }
    return 0;
}

void TextEditorWindow::doNewFile()
{
    current_path_.clear();
    content_.clear();
    has_unsaved_changes_ = false;
    is_untitled_ = true;
    setStatus("New file");
}

void TextEditorWindow::doLoadFile(const std::string& path)
{
    std::string fileContent;
    sys::Status status = sys::filesystem::readFile(path, fileContent);
    if (!status) {
        setStatus("Error opening file: " + status.message, true);
        return;
    }

    current_path_ = path;
    content_ = fileContent;
    has_unsaved_changes_ = false;
    is_untitled_ = false;
    setStatus("Opened " + path);
}

void TextEditorWindow::doSaveFile()
{
    if (current_path_.empty()) {
        // No path yet, fall back to Save As.
        show_save_as_dialog_ = true;
        std::strncpy(save_path_buffer_, current_path_.c_str(), sizeof(save_path_buffer_) - 1);
        save_path_buffer_[sizeof(save_path_buffer_) - 1] = '\0';
        return;
    }

    doSaveFileAs(current_path_);
}

void TextEditorWindow::doSaveFileAs(const std::string& path)
{
    if (path.empty()) {
        setStatus("Error: Path cannot be empty", true);
        return;
    }

    sys::Status status = sys::filesystem::writeFile(path, content_);
    if (!status) {
        setStatus("Error saving file: " + status.message, true);
        return;
    }

    current_path_ = path;
    has_unsaved_changes_ = false;
    is_untitled_ = false;
    setStatus("Saved " + path);
}

void TextEditorWindow::requestNewFile()
{
    if (has_unsaved_changes_) {
        pending_action_ = PendingAction::New;
        show_unsaved_dialog_ = true;
        return;
    }

    doNewFile();
}

void TextEditorWindow::requestOpenFile()
{
    show_open_dialog_ = true;
    open_path_buffer_[0] = '\0';
}

void TextEditorWindow::requestClose()
{
    if (has_unsaved_changes_) {
        pending_action_ = PendingAction::Close;
        show_unsaved_dialog_ = true;
        return;
    }

    open_ = false;
}

void TextEditorWindow::renderMenuBar()
{
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.5f, 0.8f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.6f, 0.9f, 1.0f));

    if (ImGui::Button("New", ImVec2(70.0f, 0.0f))) {
        requestNewFile();
    }
    ImGui::SameLine();

    if (ImGui::Button("Open...", ImVec2(80.0f, 0.0f))) {
        requestOpenFile();
    }
    ImGui::SameLine();

    if (ImGui::Button("Save", ImVec2(70.0f, 0.0f))) {
        doSaveFile();
    }
    ImGui::SameLine();

    if (ImGui::Button("Save As...", ImVec2(90.0f, 0.0f))) {
        show_save_as_dialog_ = true;
        std::strncpy(save_path_buffer_, current_path_.c_str(), sizeof(save_path_buffer_) - 1);
        save_path_buffer_[sizeof(save_path_buffer_) - 1] = '\0';
    }

    ImGui::PopStyleColor(2);
    ImGui::Separator();
}

void TextEditorWindow::renderEditor()
{
    ImGuiInputTextFlags flags = ImGuiInputTextFlags_AllowTabInput | ImGuiInputTextFlags_CallbackResize;

    // Reserve at least one byte so InputTextMultiline always has a valid buffer.
    if (content_.capacity() == 0) {
        content_.reserve(1);
    }

    ImVec2 editorSize = ImVec2(-1.0f, -30.0f);
    bool changed = ImGui::InputTextMultiline(
        "##TextEditorContent",
        content_.data(),
        content_.capacity() + 1,
        editorSize,
        flags,
        &TextEditorWindow::inputTextResizeCallback,
        &content_);

    if (changed) {
        has_unsaved_changes_ = true;
    }
}

void TextEditorWindow::renderStatusBar()
{
    ImGui::Separator();

    std::string name = getFilename(current_path_);
    ImGui::TextUnformatted(name.c_str());

    if (has_unsaved_changes_) {
        // A small dot next to the filename that pulses while there are
        // unsaved changes, instead of a static "*" marker.
        ImGui::SameLine();
        float pulse = 0.35f + 0.65f * (0.5f + 0.5f * sinf(static_cast<float>(ImGui::GetTime()) * 4.0f));
        ImVec2 cursor = ImGui::GetCursorScreenPos();
        float radius = 4.0f;
        ImVec2 center(cursor.x + radius + 2.0f, cursor.y + ImGui::GetTextLineHeight() * 0.5f);
        ImU32 dotColor = ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 0.75f, 0.25f, pulse));
        ImGui::GetWindowDrawList()->AddCircleFilled(center, radius, dotColor);
        ImGui::Dummy(ImVec2(radius * 2.0f + 6.0f, ImGui::GetTextLineHeight()));
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.25f, 1.0f), "unsaved");
    }

    renderToast();
}

void TextEditorWindow::renderToast()
{
    if (status_message_.empty()) {
        return;
    }

    const double kFadeIn = 0.15;
    const double kHold = 1.4;
    const double kFadeOut = 0.5;
    const double kTotal = kFadeIn + kHold + kFadeOut;

    double elapsed = ImGui::GetTime() - status_message_time_;
    if (elapsed < 0.0 || elapsed > kTotal) {
        return;
    }

    float alpha;
    if (elapsed < kFadeIn) {
        alpha = static_cast<float>(elapsed / kFadeIn);
    } else if (elapsed < kFadeIn + kHold) {
        alpha = 1.0f;
    } else {
        alpha = static_cast<float>(1.0 - (elapsed - kFadeIn - kHold) / kFadeOut);
    }
    alpha = clamp01(alpha);

    // Slides down slightly as it fades in, settles, then just fades out.
    float slideOffset = (1.0f - clamp01(static_cast<float>(elapsed / kFadeIn))) * -12.0f;

    ImVec2 windowPos = ImGui::GetWindowPos();
    ImVec2 windowSize = ImGui::GetWindowSize();
    ImVec2 textSize = ImGui::CalcTextSize(status_message_.c_str());

    ImVec2 padding(14.0f, 8.0f);
    ImVec2 boxSize(textSize.x + padding.x * 2.0f, textSize.y + padding.y * 2.0f);
    ImVec2 boxPos(
        windowPos.x + windowSize.x - boxSize.x - 16.0f,
        windowPos.y + 36.0f + slideOffset);

    ImVec4 base = status_is_error_
        ? ImVec4(0.75f, 0.24f, 0.24f, 1.0f)
        : ImVec4(0.24f, 0.62f, 0.42f, 1.0f);

    ImU32 bgColor = ImGui::ColorConvertFloat4ToU32(ImVec4(base.x, base.y, base.z, alpha * 0.95f));
    ImU32 textColor = ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 1.0f, alpha));

    ImDrawList* drawList = ImGui::GetForegroundDrawList();
    drawList->AddRectFilled(boxPos, ImVec2(boxPos.x + boxSize.x, boxPos.y + boxSize.y), bgColor, 6.0f);
    drawList->AddText(ImVec2(boxPos.x + padding.x, boxPos.y + padding.y), textColor, status_message_.c_str());
}

void TextEditorWindow::renderOpenDialog()
{
    if (!show_open_dialog_) {
        return;
    }

    ImVec2 displaySize = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowSize(ImVec2(450.0f, 150.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(displaySize.x * 0.5f - 225.0f, displaySize.y * 0.5f - 75.0f), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Open File", &show_open_dialog_)) {
        ImGui::TextUnformatted("File path:");
        ImGui::InputText("##OpenPath", open_path_buffer_, sizeof(open_path_buffer_));

        ImGui::Spacing();
        if (ImGui::Button("Open", ImVec2(100.0f, 0.0f))) {
            std::string path(open_path_buffer_);
            if (!path.empty()) {
                show_open_dialog_ = false;
                openFile(path);
            } else {
                setStatus("Error: Path cannot be empty", true);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(100.0f, 0.0f))) {
            show_open_dialog_ = false;
        }
    }
    ImGui::End();
}

void TextEditorWindow::renderSaveAsDialog()
{
    if (!show_save_as_dialog_) {
        return;
    }

    ImVec2 displaySize = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowSize(ImVec2(450.0f, 150.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(displaySize.x * 0.5f - 225.0f, displaySize.y * 0.5f - 75.0f), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Save As", &show_save_as_dialog_)) {
        ImGui::TextUnformatted("File path:");
        ImGui::InputText("##SaveAsPath", save_path_buffer_, sizeof(save_path_buffer_));

        ImGui::Spacing();
        if (ImGui::Button("Save", ImVec2(100.0f, 0.0f))) {
            std::string path(save_path_buffer_);
            if (!path.empty()) {
                doSaveFileAs(path);
                show_save_as_dialog_ = false;
            } else {
                setStatus("Error: Path cannot be empty", true);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(100.0f, 0.0f))) {
            show_save_as_dialog_ = false;
        }
    }
    ImGui::End();
}

void TextEditorWindow::renderUnsavedChangesDialog()
{
    if (!show_unsaved_dialog_) {
        return;
    }

    ImVec2 displaySize = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowSize(ImVec2(400.0f, 150.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(displaySize.x * 0.5f - 200.0f, displaySize.y * 0.5f - 75.0f), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Unsaved Changes", &show_unsaved_dialog_)) {
        ImGui::TextWrapped("You have unsaved changes. What would you like to do?");

        ImGui::Spacing();

        if (ImGui::Button("Save", ImVec2(90.0f, 0.0f))) {
            doSaveFile();
            if (!has_unsaved_changes_) {
                show_unsaved_dialog_ = false;

                switch (pending_action_) {
                    case PendingAction::New:
                        doNewFile();
                        break;
                    case PendingAction::Open:
                        doLoadFile(pending_open_path_);
                        break;
                    case PendingAction::Close:
                        open_ = false;
                        break;
                    default:
                        break;
                }
                pending_action_ = PendingAction::None;
                pending_open_path_.clear();
            }
        }
        ImGui::SameLine();

        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.8f, 0.2f, 0.2f, 1.0f));
        if (ImGui::Button("Discard", ImVec2(90.0f, 0.0f))) {
            show_unsaved_dialog_ = false;

            switch (pending_action_) {
                case PendingAction::New:
                    doNewFile();
                    break;
                case PendingAction::Open:
                    doLoadFile(pending_open_path_);
                    break;
                case PendingAction::Close:
                    open_ = false;
                    break;
                default:
                    break;
            }
            pending_action_ = PendingAction::None;
            pending_open_path_.clear();
        }
        ImGui::PopStyleColor();
        ImGui::SameLine();

        if (ImGui::Button("Cancel", ImVec2(90.0f, 0.0f))) {
            show_unsaved_dialog_ = false;
            pending_action_ = PendingAction::None;
            pending_open_path_.clear();
        }
    }
    ImGui::End();
}

void TextEditorWindow::render()
{
    if (!open_) {
        return;
    }

    std::string windowTitle = title_ + " - " + getFilename(current_path_);
    if (has_unsaved_changes_) {
        windowTitle += " *";
    }

    ImGui::SetNextWindowSize(size_, ImGuiCond_FirstUseEver);

    // Quick fade-in whenever the window (re)opens, instead of popping in at full opacity.
    const float kFadeInDuration = 0.22f;
    float fadeElapsed = static_cast<float>(ImGui::GetTime() - open_time_);
    float windowAlpha = clamp01(fadeElapsed / kFadeInDuration);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, windowAlpha);

    bool stillOpen = open_;
    if (ImGui::Begin(windowTitle.c_str(), &stillOpen)) {
        renderMenuBar();

        if (ImGui::BeginChild("EditorArea", ImVec2(0.0f, -30.0f), true)) {
            renderEditor();
        }
        ImGui::EndChild();

        renderStatusBar();
    }
    ImGui::End();
    ImGui::PopStyleVar();

    // The window's own close button (X) was clicked.
    if (!stillOpen && open_) {
        requestClose();
    }

    renderOpenDialog();
    renderSaveAsDialog();
    renderUnsavedChangesDialog();
}

} // namespace nebula
