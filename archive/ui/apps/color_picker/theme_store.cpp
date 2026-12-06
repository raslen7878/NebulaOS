#include "apps/color_picker/theme_store.hpp"

#include "nebula/sys/filesystem.hpp"

#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <string>

namespace nebula {
namespace theme_store {

const char* const kDefaultPath = "/home/.nebula/theme.conf";

namespace {

std::string parentPath(const std::string& path)
{
    const size_t slash = path.find_last_of('/');
    if (slash == std::string::npos) {
        return ".";
    }
    if (slash == 0) {
        return "/";
    }
    return path.substr(0, slash);
}

std::string trim(const std::string& s)
{
    size_t begin = 0;
    size_t end = s.size();
    while (begin < end && (s[begin] == ' ' || s[begin] == '\t' || s[begin] == '\r')) {
        ++begin;
    }
    while (end > begin && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r')) {
        --end;
    }
    return s.substr(begin, end - begin);
}

void writeColor(std::ostringstream& out, const char* key, const ImVec4& c)
{
    char buffer[96];
    std::snprintf(buffer, sizeof(buffer), "%s=%.4f,%.4f,%.4f,%.4f\n",
        key, c.x, c.y, c.z, c.w);
    out << buffer;
}

// Returns false when the value is not four comma-separated numbers, leaving
// the destination untouched.
bool parseColor(const std::string& value, ImVec4& dest)
{
    float v[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    size_t start = 0;
    int count = 0;

    while (count < 4 && start <= value.size()) {
        const size_t comma = value.find(',', start);
        const std::string piece = trim(value.substr(start,
            comma == std::string::npos ? std::string::npos : comma - start));
        if (piece.empty()) {
            return false;
        }

        char* endptr = nullptr;
        const float parsed = std::strtof(piece.c_str(), &endptr);
        if (endptr == piece.c_str()) {
            return false;
        }
        v[count++] = parsed;

        if (comma == std::string::npos) {
            break;
        }
        start = comma + 1;
    }

    if (count < 3) {
        return false;
    }

    dest = ImVec4(v[0], v[1], v[2], count >= 4 ? v[3] : 1.0f);
    return true;
}

bool parseFloat(const std::string& value, float& dest)
{
    char* endptr = nullptr;
    const float parsed = std::strtof(value.c_str(), &endptr);
    if (endptr == value.c_str()) {
        return false;
    }
    dest = parsed;
    return true;
}

} // namespace

sys::Status save(const Theme& theme, const std::string& path)
{
    // Ignore the result: the directory usually exists already, and a real
    // failure will surface from writeFile with a better message.
    sys::filesystem::createDirectory(parentPath(path));

    std::ostringstream out;
    out << "# Nebula theme\n";
    writeColor(out, "background", theme.background);
    writeColor(out, "panel", theme.panel);
    writeColor(out, "accent", theme.accent);
    writeColor(out, "text", theme.text);
    writeColor(out, "muted", theme.muted);
    writeColor(out, "success", theme.success);

    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "radius=%.2f\npadding=%.2f\n",
        theme.radius, theme.padding);
    out << buffer;

    return sys::filesystem::writeFile(path, out.str());
}

sys::Status load(Theme& theme, const std::string& path)
{
    std::string content;
    sys::Status status = sys::filesystem::readFile(path, content);
    if (!status) {
        return status;
    }

    std::istringstream in(content);
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }

        const size_t eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }

        const std::string key = trim(line.substr(0, eq));
        const std::string value = trim(line.substr(eq + 1));

        if (key == "background") {
            parseColor(value, theme.background);
        } else if (key == "panel") {
            parseColor(value, theme.panel);
        } else if (key == "accent") {
            parseColor(value, theme.accent);
        } else if (key == "text") {
            parseColor(value, theme.text);
        } else if (key == "muted") {
            parseColor(value, theme.muted);
        } else if (key == "success") {
            parseColor(value, theme.success);
        } else if (key == "radius") {
            parseFloat(value, theme.radius);
        } else if (key == "padding") {
            parseFloat(value, theme.padding);
        }
    }

    return sys::Status{};
}

bool exists(const std::string& path)
{
    sys::filesystem::FileInfo info;
    return static_cast<bool>(sys::filesystem::stat(path, info)) && !info.is_directory;
}

} // namespace theme_store
} // namespace nebula
