#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "imgui.h"
#include "nebula/ui.hpp"
#include "nebula/sys/filesystem.hpp"

namespace nebula {

class Desktop;

class FileManagerWindow : public Window {
public:
    FileManagerWindow(std::string title = "Nebula File Manager", float w = 1000.0f, float h = 600.0f);
    ~FileManagerWindow() override = default;

    void render() override;

    void navigateTo(const std::string& path);
    void setOpen(bool open);
    bool isOpen() const;
    void setDesktop(Desktop* desktop);

private:
    enum class SortColumn {
        Name,
        Type,
        Size,
        Modified
    };

    struct FileEntry {
        std::string name;
        std::string path;
        bool is_directory = false;
        std::uint64_t size = 0;
        std::uint64_t modified_epoch = 0;
        std::string type_label;
    };

    void navigateHome();
    void navigateUp();
    void refreshDirectory();
    void applySort();
    bool isHiddenFile(const std::string& name) const;
    bool isTextFile(const std::string& path) const;
    bool isSupportedImage(const std::string& path) const;
    void openEntry(const FileEntry& entry);
    void openTextFile(const std::string& path);
    void closeTextViewer();
    void setSort(SortColumn column);
    void renderToolbar();
    void renderBreadcrumbs();
    void renderFileList();
    void renderStatusBar();
    void renderTextViewer();
    void renderTransferDialog();
    void renderCreateDirectoryDialog();
    void renderCreateFileDialog();
    void renderRenameDialog();
    void renderDeleteConfirmDialog();

    std::string current_path_;
    std::string home_path_;
    std::vector<FileEntry> entries_;
    std::string status_message_;
    int selected_entry_ = -1;
    bool refresh_needed_ = true;
    bool show_hidden_files_ = false;
    bool sort_ascending_ = true;
    SortColumn sort_column_ = SortColumn::Name;
    Desktop* desktop_ = nullptr;

    bool show_create_dir_dialog_ = false;
    bool show_create_file_dialog_ = false;
    bool show_rename_dialog_ = false;
    bool show_delete_confirm_ = false;
    bool show_text_viewer_ = false;
    bool show_copy_dialog_ = false;
    bool show_move_dialog_ = false;

    char create_name_buffer_[256] = {};
    char rename_buffer_[256] = {};
    char transfer_buffer_[512] = {};
    std::string viewer_content_;
    std::string viewer_title_;
    std::string pending_delete_path_;
    std::string pending_transfer_source_;
};

} // namespace nebula
