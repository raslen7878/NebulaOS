#include "apps/file_manager/file_manager.hpp"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

namespace nebula {

namespace {

std::string formatSize(std::uint64_t bytes)
{
    if (bytes < 1024) {
        return std::to_string(bytes) + " B";
    }
    if (bytes < 1024 * 1024) {
        return std::to_string(bytes / 1024) + " KB";
    }
    if (bytes < 1024 * 1024 * 1024) {
        return std::to_string(bytes / (1024 * 1024)) + " MB";
    }
    return std::to_string(bytes / (1024 * 1024 * 1024)) + " GB";
}

std::string toLower(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

std::string getFilename(const std::string& path)
{
    const size_t lastSlash = path.find_last_of('/');
    if (lastSlash == std::string::npos) {
        return path;
    }
    return path.substr(lastSlash + 1);
}

std::string getParentPath(const std::string& path)
{
    if (path.empty() || path == "/") {
        return "/";
    }

    std::string p = path;
    while (!p.empty() && p.back() == '/') {
        p.pop_back();
    }

    const size_t lastSlash = p.find_last_of('/');
    if (lastSlash == std::string::npos) {
        return ".";
    }
    if (lastSlash == 0) {
        return "/";
    }
    return p.substr(0, lastSlash);
}

std::string joinPaths(const std::string& a, const std::string& b)
{
    if (a.empty()) {
        return b;
    }
    if (b.empty()) {
        return a;
    }
    if (a == "/") {
        return "/" + b;
    }
    if (a.back() == '/') {
        return a + b;
    }
    return a + "/" + b;
}

std::vector<std::string> splitPathSegments(const std::string& path)
{
    std::vector<std::string> segments;
    if (path.empty()) {
        return segments;
    }

    std::string normalized = path;
    while (!normalized.empty() && normalized.back() == '/') {
        normalized.pop_back();
    }
    if (normalized.empty()) {
        return {"/"};
    }

    size_t start = 0;
    if (normalized[0] == '/') {
        segments.push_back("/");
        start = 1;
    }

    size_t pos = normalized.find('/', start);
    while (pos != std::string::npos) {
        if (pos > start) {
            segments.push_back(normalized.substr(start, pos - start));
        }
        start = pos + 1;
        pos = normalized.find('/', start);
    }
    if (start < normalized.size()) {
        segments.push_back(normalized.substr(start));
    }
    return segments;
}

std::uint64_t getModifiedEpoch(const std::string& path)
{
    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) {
        return 0;
    }

    const auto lastWrite = std::filesystem::last_write_time(path, ec);
    if (ec) {
        return 0;
    }

    const auto duration = lastWrite.time_since_epoch();
    return static_cast<std::uint64_t>(duration.count());
}

std::string describeFileType(const std::string& name, bool isDirectory)
{
    if (isDirectory) {
        return "Directory";
    }

    const std::string lower = toLower(name);
    if (lower.find(".png") != std::string::npos || lower.find(".jpg") != std::string::npos ||
        lower.find(".jpeg") != std::string::npos || lower.find(".bmp") != std::string::npos ||
        lower.find(".gif") != std::string::npos || lower.find(".tif") != std::string::npos ||
        lower.find(".tiff") != std::string::npos) {
        return "Image";
    }
    if (lower.find(".txt") != std::string::npos || lower.find(".md") != std::string::npos ||
        lower.find(".c") != std::string::npos || lower.find(".cc") != std::string::npos ||
        lower.find(".cpp") != std::string::npos || lower.find(".h") != std::string::npos ||
        lower.find(".hpp") != std::string::npos || lower.find(".json") != std::string::npos ||
        lower.find(".cfg") != std::string::npos || lower.find(".ini") != std::string::npos ||
        lower.find(".log") != std::string::npos || lower.find(".csv") != std::string::npos ||
        lower.find(".xml") != std::string::npos || lower.find(".yml") != std::string::npos ||
        lower.find(".yaml") != std::string::npos || lower.find(".toml") != std::string::npos ||
        lower.find(".py") != std::string::npos || lower.find(".js") != std::string::npos ||
        lower.find(".ts") != std::string::npos || lower.find(".java") != std::string::npos ||
        lower.find(".cs") != std::string::npos || lower.find(".rs") != std::string::npos ||
        lower.find(".sh") != std::string::npos || lower.find(".bash") != std::string::npos) {
        return "Text";
    }
    return "File";
}

} // namespace

FileManagerWindow::FileManagerWindow(std::string title, float w, float h)
    : Window(std::move(title), w, h)
{
    sys::Status status = sys::filesystem::currentDirectory(current_path_);
    if (!status || current_path_.empty()) {
        current_path_ = "/";
    }
    home_path_ = current_path_;
    refreshDirectory();
}

void FileManagerWindow::setOpen(bool open)
{
    open_ = open;
}

bool FileManagerWindow::isOpen() const
{
    return open_;
}

bool FileManagerWindow::isSupportedImage(const std::string& path) const
{
    const std::string lower = toLower(path);
    return lower.find(".png") != std::string::npos || lower.find(".jpg") != std::string::npos ||
           lower.find(".jpeg") != std::string::npos || lower.find(".bmp") != std::string::npos ||
           lower.find(".gif") != std::string::npos || lower.find(".tif") != std::string::npos ||
           lower.find(".tiff") != std::string::npos;
}

bool FileManagerWindow::isTextFile(const std::string& path) const
{
    const std::string lower = toLower(path);
    return lower.find(".txt") != std::string::npos || lower.find(".md") != std::string::npos ||
           lower.find(".c") != std::string::npos || lower.find(".cc") != std::string::npos ||
           lower.find(".cpp") != std::string::npos || lower.find(".h") != std::string::npos ||
           lower.find(".hpp") != std::string::npos || lower.find(".json") != std::string::npos ||
           lower.find(".cfg") != std::string::npos || lower.find(".ini") != std::string::npos ||
           lower.find(".log") != std::string::npos || lower.find(".csv") != std::string::npos ||
           lower.find(".xml") != std::string::npos || lower.find(".yml") != std::string::npos ||
           lower.find(".yaml") != std::string::npos || lower.find(".toml") != std::string::npos ||
           lower.find(".py") != std::string::npos || lower.find(".js") != std::string::npos ||
           lower.find(".ts") != std::string::npos || lower.find(".java") != std::string::npos ||
           lower.find(".cs") != std::string::npos || lower.find(".rs") != std::string::npos ||
           lower.find(".sh") != std::string::npos || lower.find(".bash") != std::string::npos;
}

void FileManagerWindow::setDesktop(Desktop* desktop)
{
    desktop_ = desktop;
}

void FileManagerWindow::navigateTo(const std::string& path)
{
    if (path.empty()) {
        return;
    }

    sys::Status status = sys::filesystem::changeDirectory(path);
    if (!status) {
        status_message_ = "Error: " + status.message;
        return;
    }

    current_path_ = path;
    refresh_needed_ = true;
    selected_entry_ = -1;
    status_message_ = "Current directory: " + current_path_;
}

void FileManagerWindow::navigateHome()
{
    if (!home_path_.empty()) {
        navigateTo(home_path_);
    }
}

void FileManagerWindow::navigateUp()
{
    const std::string parent = getParentPath(current_path_);
    if (!parent.empty()) {
        navigateTo(parent);
    }
}

void FileManagerWindow::applySort()
{
    std::sort(entries_.begin(), entries_.end(), [this](const FileEntry& a, const FileEntry& b) {
        if (a.is_directory != b.is_directory) {
            return a.is_directory && !b.is_directory;
        }

        bool compareResult = false;
        switch (sort_column_) {
            case SortColumn::Name:
                compareResult = a.name < b.name;
                break;
            case SortColumn::Type:
                compareResult = a.type_label < b.type_label || (a.type_label == b.type_label && a.name < b.name);
                break;
            case SortColumn::Size:
                compareResult = a.size < b.size || (a.size == b.size && a.name < b.name);
                break;
            case SortColumn::Modified:
                compareResult = a.modified_epoch < b.modified_epoch || (a.modified_epoch == b.modified_epoch && a.name < b.name);
                break;
        }

        if (sort_ascending_) {
            return compareResult;
        }
        return !compareResult;
    });
}

bool FileManagerWindow::isHiddenFile(const std::string& name) const
{
    return !name.empty() && name.front() == '.';
}

void FileManagerWindow::setSort(SortColumn column)
{
    if (sort_column_ == column) {
        sort_ascending_ = !sort_ascending_;
    } else {
        sort_column_ = column;
        sort_ascending_ = true;
    }
    applySort();
}

void FileManagerWindow::refreshDirectory()
{
    entries_.clear();
    std::vector<std::string> filenames;

    const sys::Status status = sys::filesystem::listDirectory(current_path_, filenames);
    if (!status) {
        status_message_ = "Error: " + status.message;
        refresh_needed_ = false;
        return;
    }

    for (const auto& filename : filenames) {
        if (!show_hidden_files_ && isHiddenFile(filename)) {
            continue;
        }

        const std::string fullPath = joinPaths(current_path_, filename);
        sys::filesystem::FileInfo info;
        const sys::Status statStatus = sys::filesystem::stat(fullPath, info);
        if (!statStatus) {
            continue;
        }

        FileEntry entry;
        entry.name = filename;
        entry.path = fullPath;
        entry.is_directory = info.is_directory;
        entry.size = info.size;
        entry.modified_epoch = getModifiedEpoch(fullPath);
        entry.type_label = describeFileType(entry.name, entry.is_directory);
        entries_.push_back(entry);
    }

    applySort();
    status_message_ = std::to_string(entries_.size()) + " visible items";
    refresh_needed_ = false;
}

void FileManagerWindow::openTextFile(const std::string& path)
{
    std::string content;
    const sys::Status status = sys::filesystem::readFile(path, content);
    if (!status) {
        status_message_ = "Error reading file: " + status.message;
        return;
    }

    viewer_content_ = content;
    viewer_title_ = getFilename(path);
    show_text_viewer_ = true;
}

void FileManagerWindow::closeTextViewer()
{
    show_text_viewer_ = false;
    viewer_content_.clear();
}

void FileManagerWindow::openEntry(const FileEntry& entry)
{
    if (entry.is_directory) {
        navigateTo(entry.path);
        return;
    }

    const std::string fullPath = entry.path;
    if (isSupportedImage(fullPath) && desktop_ != nullptr) {
        desktop_->openImageViewerAtPath(fullPath);
        return;
    }

    if (isTextFile(fullPath) && desktop_ != nullptr) {
        desktop_->openTextEditorAtPath(fullPath);
        return;
    }

    openTextFile(fullPath);
}

void FileManagerWindow::renderBreadcrumbs()
{
    std::vector<std::string> segments = splitPathSegments(current_path_);
    if (segments.empty()) {
        return;
    }

    if (ImGui::Button("Home", ImVec2(60.0f, 0.0f))) {
        navigateHome();
    }
    ImGui::SameLine();
    ImGui::TextUnformatted("/");
    ImGui::SameLine();

    std::string currentBuild;
    for (size_t i = 0; i < segments.size(); ++i) {
        const std::string& segment = segments[i];
        if (segment.empty()) {
            continue;
        }

        if (segment == "/") {
            currentBuild = "/";
            continue;
        }

        if (i > 0) {
            ImGui::SameLine();
            ImGui::TextUnformatted("/");
            ImGui::SameLine();
        }

        if (currentBuild.empty() || currentBuild == "/") {
            currentBuild = "/" + segment;
        } else {
            currentBuild = joinPaths(currentBuild, segment);
        }

        const std::string buttonLabel = segment;
        if (ImGui::Button(buttonLabel.c_str())) {
            navigateTo(currentBuild);
        }
    }
}

void FileManagerWindow::renderToolbar()
{
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.5f, 0.8f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.6f, 0.9f, 1.0f));

    if (ImGui::Button("New Folder", ImVec2(100.0f, 0.0f))) {
        show_create_dir_dialog_ = true;
        create_name_buffer_[0] = '\0';
    }
    ImGui::SameLine();

    if (ImGui::Button("New File", ImVec2(90.0f, 0.0f))) {
        show_create_file_dialog_ = true;
        create_name_buffer_[0] = '\0';
    }
    ImGui::SameLine();

    if (ImGui::Button("Refresh", ImVec2(80.0f, 0.0f))) {
        refresh_needed_ = true;
    }
    ImGui::SameLine();

    if (ImGui::Button("Up", ImVec2(60.0f, 0.0f))) {
        navigateUp();
    }
    ImGui::SameLine();

    if (ImGui::Button("Home", ImVec2(60.0f, 0.0f))) {
        navigateHome();
    }

    ImGui::SameLine();
    if (ImGui::Checkbox("Show Hidden Files", &show_hidden_files_)) {
        refresh_needed_ = true;
    }

    ImGui::SameLine();
    ImGui::TextUnformatted("Sort:");
    ImGui::SameLine();
    if (ImGui::Button("Name")) {
        setSort(SortColumn::Name);
    }
    ImGui::SameLine();
    if (ImGui::Button("Type")) {
        setSort(SortColumn::Type);
    }
    ImGui::SameLine();
    if (ImGui::Button("Size")) {
        setSort(SortColumn::Size);
    }
    ImGui::SameLine();
    if (ImGui::Button("Modified")) {
        setSort(SortColumn::Modified);
    }
    ImGui::SameLine();
    ImGui::TextUnformatted(sort_ascending_ ? "Asc" : "Desc");
    if (ImGui::Button(sort_ascending_ ? "▼" : "▲")) {
        sort_ascending_ = !sort_ascending_;
        applySort();
    }

    ImGui::PopStyleColor(2);
    ImGui::Separator();
}

void FileManagerWindow::renderFileList()
{
    if (refresh_needed_) {
        refreshDirectory();
    }

    if (ImGui::BeginTable("FileTable", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_Resizable)) {
        ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 110.0f);
        ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableHeadersRow();

        for (int i = 0; i < static_cast<int>(entries_.size()); ++i) {
            auto& entry = entries_[i];
            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            const bool selected = selected_entry_ == i;
            const bool clicked = ImGui::Selectable(entry.name.c_str(), selected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick);
            if (clicked) {
                selected_entry_ = i;
            }
            if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(1)) {
                selected_entry_ = i;
                ImGui::OpenPopup("FileContextMenu");
            }
            if (ImGui::BeginPopupContextItem("FileContextMenu")) {
                if (selected_entry_ >= 0 && selected_entry_ < static_cast<int>(entries_.size())) {
                    const auto& currentEntry = entries_[selected_entry_];
                    if (ImGui::MenuItem("Open")) {
                        openEntry(currentEntry);
                    }
                    if (ImGui::MenuItem("Rename")) {
                        show_rename_dialog_ = true;
                        std::strncpy(rename_buffer_, currentEntry.name.c_str(), sizeof(rename_buffer_) - 1);
                        rename_buffer_[sizeof(rename_buffer_) - 1] = '\0';
                    }
                    if (ImGui::MenuItem("Delete")) {
                        if (currentEntry.is_directory) {
                            status_message_ = "Directory delete is disabled for safety.";
                        } else {
                            show_delete_confirm_ = true;
                            pending_delete_path_ = currentEntry.path;
                        }
                    }
                    if (ImGui::MenuItem("Copy")) {
                        show_copy_dialog_ = true;
                        pending_transfer_source_ = currentEntry.path;
                        std::strncpy(transfer_buffer_, joinPaths(current_path_, currentEntry.name + ".copy").c_str(), sizeof(transfer_buffer_) - 1);
                        transfer_buffer_[sizeof(transfer_buffer_) - 1] = '\0';
                    }
                    if (ImGui::MenuItem("Move")) {
                        show_move_dialog_ = true;
                        pending_transfer_source_ = currentEntry.path;
                        std::strncpy(transfer_buffer_, joinPaths(current_path_, currentEntry.name).c_str(), sizeof(transfer_buffer_) - 1);
                        transfer_buffer_[sizeof(transfer_buffer_) - 1] = '\0';
                    }
                }
                ImGui::EndPopup();
            }
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) {
                openEntry(entry);
            }

            if (selected) {
                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImVec4(0.27f, 0.63f, 1.0f, 0.35f)));
            }

            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(entry.type_label.c_str());

            ImGui::TableSetColumnIndex(2);
            if (!entry.is_directory) {
                ImGui::TextUnformatted(formatSize(entry.size).c_str());
            } else {
                ImGui::TextUnformatted("-");
            }
        }

        ImGui::EndTable();
    }

    if (ImGui::BeginPopupContextWindow("FileContextMenu")) {
        if (selected_entry_ >= 0 && selected_entry_ < static_cast<int>(entries_.size())) {
            auto& currentEntry = entries_[selected_entry_];
            if (ImGui::MenuItem("Open")) {
                openEntry(currentEntry);
            }
            if (ImGui::MenuItem("Rename")) {
                show_rename_dialog_ = true;
                std::strncpy(rename_buffer_, currentEntry.name.c_str(), sizeof(rename_buffer_) - 1);
                rename_buffer_[sizeof(rename_buffer_) - 1] = '\0';
            }
            if (ImGui::MenuItem("Delete")) {
                if (currentEntry.is_directory) {
                    status_message_ = "Directory delete is disabled for safety.";
                } else {
                    show_delete_confirm_ = true;
                    pending_delete_path_ = currentEntry.path;
                }
            }
            if (ImGui::MenuItem("Copy")) {
                show_copy_dialog_ = true;
                pending_transfer_source_ = currentEntry.path;
                std::strncpy(transfer_buffer_, joinPaths(current_path_, currentEntry.name + ".copy").c_str(), sizeof(transfer_buffer_) - 1);
                transfer_buffer_[sizeof(transfer_buffer_) - 1] = '\0';
            }
            if (ImGui::MenuItem("Move")) {
                show_move_dialog_ = true;
                pending_transfer_source_ = currentEntry.path;
                std::strncpy(transfer_buffer_, joinPaths(current_path_, currentEntry.name).c_str(), sizeof(transfer_buffer_) - 1);
                transfer_buffer_[sizeof(transfer_buffer_) - 1] = '\0';
            }
        }
        ImGui::EndPopup();
    }
}

void FileManagerWindow::renderStatusBar()
{
    ImGui::Separator();
    ImGui::Text("Dir: %s | Visible: %zu | Selected: %s | Size: %s",
        current_path_.c_str(),
        entries_.size(),
        selected_entry_ >= 0 && selected_entry_ < static_cast<int>(entries_.size()) ? entries_[selected_entry_].name.c_str() : "none",
        selected_entry_ >= 0 && selected_entry_ < static_cast<int>(entries_.size()) && !entries_[selected_entry_].is_directory ? formatSize(entries_[selected_entry_].size).c_str() : "-");
}

void FileManagerWindow::renderTextViewer()
{
    if (!show_text_viewer_) {
        return;
    }

    ImVec2 displaySize = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowSize(ImVec2(600.0f, 400.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(displaySize.x * 0.5f - 300.0f, displaySize.y * 0.5f - 200.0f), ImGuiCond_FirstUseEver);

    if (ImGui::Begin(("View: " + viewer_title_).c_str(), &show_text_viewer_)) {
        if (ImGui::BeginChild("ViewerContent", ImVec2(0.0f, -30.0f), true)) {
            ImGui::TextUnformatted(viewer_content_.c_str());
        }
        ImGui::EndChild();

        if (ImGui::Button("Close")) {
            closeTextViewer();
        }
    }
    ImGui::End();
}

void FileManagerWindow::renderTransferDialog()
{
    if (!show_copy_dialog_ && !show_move_dialog_) {
        return;
    }

    const char* title = show_copy_dialog_ ? "Copy" : "Move";
    if (ImGui::Begin(title, show_copy_dialog_ ? &show_copy_dialog_ : &show_move_dialog_)) {
        ImGui::TextUnformatted("Destination path:");
        ImGui::InputText("##TransferTarget", transfer_buffer_, sizeof(transfer_buffer_));

        if (ImGui::Button("Apply")) {
            const std::string destination = transfer_buffer_;
            if (destination.empty()) {
                status_message_ = "Error: destination cannot be empty";
                return;
            }
            if (std::filesystem::exists(destination)) {
                status_message_ = "Error: destination already exists";
                return;
            }

            const sys::Status status = show_copy_dialog_
                ? sys::filesystem::copy(pending_transfer_source_, destination)
                : sys::filesystem::move(pending_transfer_source_, destination);
            if (status) {
                status_message_ = show_copy_dialog_ ? "Copied" : "Moved";
                refresh_needed_ = true;
                if (show_copy_dialog_) {
                    show_copy_dialog_ = false;
                } else {
                    show_move_dialog_ = false;
                }
                selected_entry_ = -1;
            } else {
                status_message_ = "Error: " + status.message;
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            show_copy_dialog_ = false;
            show_move_dialog_ = false;
        }
    }
    ImGui::End();
}

void FileManagerWindow::renderCreateDirectoryDialog()
{
    if (!show_create_dir_dialog_) {
        return;
    }

    ImVec2 displaySize = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowSize(ImVec2(400.0f, 150.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(displaySize.x * 0.5f - 200.0f, displaySize.y * 0.5f - 75.0f), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Create Folder", &show_create_dir_dialog_)) {
        ImGui::TextUnformatted("Folder name:");
        ImGui::InputText("##FolderName", create_name_buffer_, sizeof(create_name_buffer_));

        ImGui::Spacing();
        if (ImGui::Button("Create", ImVec2(100.0f, 0.0f))) {
            std::string name(create_name_buffer_);
            if (!name.empty()) {
                const std::string newPath = joinPaths(current_path_, name);
                const sys::Status status = sys::filesystem::createDirectory(newPath);
                if (status) {
                    status_message_ = "Folder created";
                    refresh_needed_ = true;
                    show_create_dir_dialog_ = false;
                } else {
                    status_message_ = "Error: " + status.message;
                }
            } else {
                status_message_ = "Error: Name cannot be empty";
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(100.0f, 0.0f))) {
            show_create_dir_dialog_ = false;
        }
    }
    ImGui::End();
}

void FileManagerWindow::renderCreateFileDialog()
{
    if (!show_create_file_dialog_) {
        return;
    }

    ImVec2 displaySize = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowSize(ImVec2(400.0f, 150.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(displaySize.x * 0.5f - 200.0f, displaySize.y * 0.5f - 75.0f), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Create File", &show_create_file_dialog_)) {
        ImGui::TextUnformatted("File name:");
        ImGui::InputText("##FileName", create_name_buffer_, sizeof(create_name_buffer_));

        ImGui::Spacing();
        if (ImGui::Button("Create", ImVec2(100.0f, 0.0f))) {
            std::string name(create_name_buffer_);
            if (!name.empty()) {
                const std::string newPath = joinPaths(current_path_, name);
                const sys::Status status = sys::filesystem::createFile(newPath);
                if (status) {
                    status_message_ = "File created";
                    refresh_needed_ = true;
                    show_create_file_dialog_ = false;
                } else {
                    status_message_ = "Error: " + status.message;
                }
            } else {
                status_message_ = "Error: Name cannot be empty";
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(100.0f, 0.0f))) {
            show_create_file_dialog_ = false;
        }
    }
    ImGui::End();
}

void FileManagerWindow::renderRenameDialog()
{
    if (!show_rename_dialog_) {
        return;
    }

    ImVec2 displaySize = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowSize(ImVec2(400.0f, 150.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(displaySize.x * 0.5f - 200.0f, displaySize.y * 0.5f - 75.0f), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Rename", &show_rename_dialog_)) {
        ImGui::TextUnformatted("New name:");
        ImGui::InputText("##NewName", rename_buffer_, sizeof(rename_buffer_));

        ImGui::Spacing();
        if (ImGui::Button("Rename", ImVec2(100.0f, 0.0f))) {
            std::string newName(rename_buffer_);
            if (!newName.empty() && selected_entry_ >= 0) {
                const std::string oldPath = joinPaths(current_path_, entries_[selected_entry_].name);
                const std::string newPath = joinPaths(current_path_, newName);
                const sys::Status status = sys::filesystem::rename(oldPath, newPath);
                if (status) {
                    status_message_ = "Renamed";
                    refresh_needed_ = true;
                    show_rename_dialog_ = false;
                    selected_entry_ = -1;
                } else {
                    status_message_ = "Error: " + status.message;
                }
            } else {
                status_message_ = "Error: Invalid name";
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(100.0f, 0.0f))) {
            show_rename_dialog_ = false;
        }
    }
    ImGui::End();
}

void FileManagerWindow::renderDeleteConfirmDialog()
{
    if (!show_delete_confirm_) {
        return;
    }

    ImVec2 displaySize = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowSize(ImVec2(400.0f, 150.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(displaySize.x * 0.5f - 200.0f, displaySize.y * 0.5f - 75.0f), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Confirm Delete", &show_delete_confirm_)) {
        ImGui::TextWrapped("Are you sure you want to delete:\n%s", getFilename(pending_delete_path_).c_str());

        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.8f, 0.2f, 0.2f, 1.0f));
        if (ImGui::Button("Delete", ImVec2(100.0f, 0.0f))) {
            const sys::Status status = sys::filesystem::deleteFile(pending_delete_path_);
            if (status) {
                status_message_ = "Deleted";
                refresh_needed_ = true;
                show_delete_confirm_ = false;
                selected_entry_ = -1;
            } else {
                status_message_ = "Error: " + status.message;
            }
        }
        ImGui::PopStyleColor();
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(100.0f, 0.0f))) {
            show_delete_confirm_ = false;
        }
    }
    ImGui::End();
}

void FileManagerWindow::render()
{
    if (!open_) {
        return;
    }

    ImGui::SetNextWindowSize(size_, ImGuiCond_FirstUseEver);
    if (ImGui::Begin(title_.c_str(), &open_)) {
        renderBreadcrumbs();
        ImGui::SameLine();
        ImGui::TextDisabled("%s", current_path_.c_str());

        ImGui::Spacing();
        renderToolbar();

        if (ImGui::BeginChild("FileListArea", ImVec2(0.0f, -30.0f), true)) {
            renderFileList();
        }
        ImGui::EndChild();

        renderStatusBar();
    }
    ImGui::End();

    renderTransferDialog();
    renderCreateDirectoryDialog();
    renderCreateFileDialog();
    renderRenameDialog();
    renderDeleteConfirmDialog();
    renderTextViewer();
}

} // namespace nebula
