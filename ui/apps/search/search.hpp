#pragma once

#include <string>
#include <vector>

#include "imgui.h"
#include "nebula/ui.hpp"
#include "nebula/sys/filesystem.hpp"

namespace nebula {

class Desktop;

class SearchWindow : public Window {
public:
    SearchWindow(std::string title = "Nebula Search", float w = 900.0f, float h = 620.0f);
    ~SearchWindow() override = default;

    void render() override;

    void setOpen(bool open);
    bool isOpen() const;
    void setDesktop(Desktop* desktop);

private:
    struct SearchResult {
        std::string name;
        std::string path;
        bool is_directory = false;
    };

    void setStatus(const std::string& message, bool isError = false);
    void runSearch();
    void searchRecursive(const std::string& directory, const std::string& query, std::vector<SearchResult>& results, int depth, bool& stop);
    void openResult(const SearchResult& result);
    void openLocation(const std::string& path);
    void applySort();
    static std::string toLower(std::string value);
    static std::string joinPaths(const std::string& a, const std::string& b);
    static std::string normalizePath(const std::string& path);
    static std::string parentPath(const std::string& path);
    static bool isWithinRoot(const std::string& candidate, const std::string& root);
    static bool isTextLike(const std::string& path);
    static bool isImageLike(const std::string& path);

    char query_buffer_[512] = {};
    char root_buffer_[512] = {};
    std::string current_root_;
    std::string status_message_;
    std::vector<SearchResult> results_;
    std::string last_query_;
    Desktop* desktop_ = nullptr;
    bool status_is_error_ = false;
    bool searching_ = false;
    std::size_t max_results_ = 500;
};

} // namespace nebula
