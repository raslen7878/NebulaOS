#include "apps/search/search.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace nebula {

SearchWindow::SearchWindow(std::string title, float w, float h)
    : Window(std::move(title), w, h)
{
    std::string current;
    const sys::Status status = sys::filesystem::currentDirectory(current);
    if (status && !current.empty()) {
        current_root_ = current;
    } else {
        current_root_ = "/";
    }
    std::strncpy(root_buffer_, current_root_.c_str(), sizeof(root_buffer_) - 1);
    root_buffer_[sizeof(root_buffer_) - 1] = '\0';
    status_message_ = "Ready";
}

void SearchWindow::setOpen(bool open)
{
    open_ = open;
}

bool SearchWindow::isOpen() const
{
    return open_;
}

void SearchWindow::setDesktop(Desktop* desktop)
{
    desktop_ = desktop;
}

void SearchWindow::setStatus(const std::string& message, bool isError)
{
    status_message_ = message;
    status_is_error_ = isError;
}

std::string SearchWindow::toLower(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

std::string SearchWindow::joinPaths(const std::string& a, const std::string& b)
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

std::string SearchWindow::normalizePath(const std::string& path)
{
    if (path.empty()) {
        return "/";
    }
    std::string normalized = path;
    while (!normalized.empty() && normalized.back() == '/') {
        normalized.pop_back();
    }
    if (normalized.empty()) {
        return "/";
    }
    return normalized;
}

std::string SearchWindow::parentPath(const std::string& path)
{
    std::string normalized = normalizePath(path);
    if (normalized.empty() || normalized == "/") {
        return "/";
    }

    const std::size_t pos = normalized.find_last_of('/');
    if (pos == std::string::npos || pos == 0) {
        return "/";
    }
    return normalized.substr(0, pos);
}

bool SearchWindow::isWithinRoot(const std::string& candidate, const std::string& root)
{
    std::string normalizedCandidate = normalizePath(candidate);
    std::string normalizedRoot = normalizePath(root);

    if (normalizedRoot == "/") {
        return true;
    }
    if (normalizedCandidate == normalizedRoot) {
        return true;
    }

    const std::string prefix = normalizedRoot + "/";
    return normalizedCandidate.compare(0, prefix.size(), prefix) == 0;
}

bool SearchWindow::isTextLike(const std::string& path)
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

bool SearchWindow::isImageLike(const std::string& path)
{
    const std::string lower = toLower(path);
    return lower.find(".png") != std::string::npos || lower.find(".jpg") != std::string::npos ||
           lower.find(".jpeg") != std::string::npos || lower.find(".bmp") != std::string::npos ||
           lower.find(".gif") != std::string::npos || lower.find(".tif") != std::string::npos ||
           lower.find(".tiff") != std::string::npos;
}

void SearchWindow::searchRecursive(const std::string& directory, const std::string& query, std::vector<SearchResult>& results, int depth, bool& stop)
{
    if (stop || depth > 32) {
        return;
    }

    std::vector<std::string> entries;
    const sys::Status listStatus = sys::filesystem::listDirectory(directory, entries);
    if (!listStatus) {
        setStatus("Error: " + listStatus.message, true);
        stop = true;
        return;
    }

    for (const auto& entryName : entries) {
        if (stop) {
            break;
        }

        if (results.size() >= max_results_) {
            stop = true;
            break;
        }

        const std::string candidatePath = joinPaths(directory, entryName);
        if (!isWithinRoot(candidatePath, current_root_)) {
            continue;
        }

        sys::filesystem::FileInfo info;
        const sys::Status statStatus = sys::filesystem::stat(candidatePath, info);
        if (!statStatus) {
            continue;
        }

        const std::string lowerName = toLower(info.name.empty() ? entryName : info.name);
        const std::string lowerQuery = toLower(query);

        if (lowerName.find(lowerQuery) != std::string::npos) {
            SearchResult result;
            result.name = info.name.empty() ? entryName : info.name;
            result.path = candidatePath;
            result.is_directory = info.is_directory;
            results.push_back(result);
        }

        if (info.is_directory) {
            searchRecursive(candidatePath, query, results, depth + 1, stop);
        }
    }
}

void SearchWindow::applySort()
{
    std::sort(results_.begin(), results_.end(), [](const SearchResult& a, const SearchResult& b) {
        if (a.is_directory != b.is_directory) {
            return a.is_directory && !b.is_directory;
        }
        return a.name < b.name;
    });
}

void SearchWindow::runSearch()
{
    const std::string query = query_buffer_;
    if (query.empty()) {
        results_.clear();
        status_message_ = "Enter a search term";
        status_is_error_ = false;
        return;
    }

    if (root_buffer_[0] == '\0') {
        std::strncpy(root_buffer_, current_root_.c_str(), sizeof(root_buffer_) - 1);
        root_buffer_[sizeof(root_buffer_) - 1] = '\0';
    }

    current_root_ = normalizePath(root_buffer_);
    sys::filesystem::FileInfo info;
    const sys::Status rootStatus = sys::filesystem::stat(current_root_, info);
    if (!rootStatus || !info.is_directory) {
        setStatus("Error: invalid search root", true);
        return;
    }

    last_query_ = query;
    results_.clear();
    searching_ = true;
    setStatus("Searching...", false);

    bool stop = false;
    searchRecursive(current_root_, query, results_, 0, stop);
    searching_ = false;

    applySort();

    if (stop && results_.size() >= max_results_) {
        setStatus("Showing first 500 matches", false);
    } else if (results_.empty()) {
        setStatus("No results", false);
    } else {
        setStatus("Found " + std::to_string(results_.size()) + " result(s)", false);
    }
}

void SearchWindow::openLocation(const std::string& path)
{
    if (!desktop_) {
        setStatus("No file manager is available", true);
        return;
    }

    const std::string target = path.empty() ? current_root_ : parentPath(path);
    desktop_->openFileManagerAtPath(target);
}

void SearchWindow::openResult(const SearchResult& result)
{
    if (!desktop_) {
        setStatus("No desktop integration is available", true);
        return;
    }

    if (result.is_directory) {
        desktop_->openFileManagerAtPath(result.path);
        return;
    }

    if (isImageLike(result.path)) {
        desktop_->openImageViewerAtPath(result.path);
        return;
    }

    if (isTextLike(result.path)) {
        desktop_->openTextEditorAtPath(result.path);
        return;
    }

    openLocation(result.path);
}

void SearchWindow::render()
{
    if (!open_) {
        return;
    }

    ImGui::SetNextWindowSize(size_, ImGuiCond_FirstUseEver);
    if (ImGui::Begin(title_.c_str(), &open_)) {
        ImGui::PushID("SearchInput");
        const bool searchSubmitted = ImGui::InputText("Search", query_buffer_, sizeof(query_buffer_), ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::PopID();
        ImGui::SameLine();
        ImGui::PushID("SearchButton");
        if (ImGui::Button("Search") || searchSubmitted) {
            runSearch();
        }
        ImGui::PopID();

        ImGui::PushID("RootInput");
        ImGui::InputText("Root", root_buffer_, sizeof(root_buffer_));
        ImGui::PopID();
        ImGui::SameLine();
        if (ImGui::Button("Use Root")) {
            current_root_ = normalizePath(root_buffer_);
            sys::filesystem::FileInfo info;
            if (sys::filesystem::stat(current_root_, info) && info.is_directory) {
                setStatus("Search root updated", false);
            } else {
                setStatus("Error: invalid search root", true);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Current Dir")) {
            std::string current;
            const sys::Status status = sys::filesystem::currentDirectory(current);
            if (status && !current.empty()) {
                current_root_ = current;
                std::strncpy(root_buffer_, current_root_.c_str(), sizeof(root_buffer_) - 1);
                root_buffer_[sizeof(root_buffer_) - 1] = '\0';
                setStatus("Using current directory", false);
            } else {
                setStatus("Error: unable to resolve current directory", true);
            }
        }

        if (searching_) {
            ImGui::TextUnformatted("Searching...");
        } else if (results_.empty()) {
            ImGui::TextUnformatted(status_message_.c_str());
        } else {
            ImGui::Text("%zu results for '%s'", results_.size(), last_query_.c_str());
        }

        ImGui::Separator();

        if (ImGui::BeginTable("SearchResults", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingStretchProp)) {
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 120.0f);
            ImGui::TableSetupColumn("Path", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableHeadersRow();

            for (std::size_t i = 0; i < results_.size(); ++i) {
                const SearchResult& result = results_[i];
                ImGui::PushID(static_cast<int>(i));
                ImGui::TableNextRow();

                ImGui::TableSetColumnIndex(0);
                const bool selected = false;
                if (ImGui::Selectable(result.name.c_str(), selected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick)) {
                    openResult(result);
                }
                const std::string popup_id = std::string("ResultContextMenu_") + std::to_string(i);
                if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(1)) {
                    ImGui::OpenPopup(popup_id.c_str());
                    ImGui::SetItemDefaultFocus();
                }

                if (ImGui::BeginPopupContextItem(popup_id.c_str())) {
                    if (ImGui::MenuItem("Open")) {
                        openResult(result);
                    }
                    if (ImGui::MenuItem("Open Location")) {
                        openLocation(result.path);
                    }
                    if (ImGui::MenuItem("Copy Path")) {
                        ImGui::SetClipboardText(result.path.c_str());
                        setStatus("Copied path", false);
                    }
                    ImGui::EndPopup();
                }

                if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) {
                    openResult(result);
                }

                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted(result.is_directory ? "Directory" : "File");

                ImGui::TableSetColumnIndex(2);
                ImGui::TextUnformatted(result.path.c_str());
                ImGui::PopID();
            }

            ImGui::EndTable();
        }

        if (results_.empty() && !searching_) {
            ImGui::TextUnformatted("No results");
        }

        ImGui::Separator();
        ImGui::TextUnformatted(status_message_.c_str());
    }
    ImGui::End();
}

} // namespace nebula
