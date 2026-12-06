#include "apps/image_viewer/image_viewer.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include "../../os_ui/stb_image.h"

namespace nebula {

namespace {

std::string toLower(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

bool hasExtension(const std::string& path, const std::string& extension)
{
    const std::string lower = toLower(path);
    const std::string ext = toLower(extension);
    return lower.size() >= ext.size() &&
           lower.compare(lower.size() - ext.size(), ext.size(), ext) == 0;
}

std::string getFilename(const std::string& path)
{
    if (path.empty()) {
        return "Untitled";
    }

    const std::size_t pos = path.find_last_of('/');
    if (pos == std::string::npos) {
        return path;
    }
    return path.substr(pos + 1);
}

std::string joinPaths(const std::string& left, const std::string& right)
{
    if (left.empty()) {
        return right;
    }
    if (right.empty()) {
        return left;
    }
    if (left.back() == '/') {
        return left + right;
    }
    return left + "/" + right;
}

std::string getParentDirectory(const std::string& path)
{
    if (path.empty()) {
        return ".";
    }

    std::filesystem::path p(path);
    if (p.has_parent_path()) {
        return p.parent_path().string();
    }
    return ".";
}

} // namespace

ImageViewerWindow::ImageViewerWindow(std::string title, float w, float h)
    : Window(std::move(title), w, h)
{
    open_path_buffer_[0] = '\0';
    setStatus("Ready");
}

ImageViewerWindow::~ImageViewerWindow()
{
    unloadTexture();
    unloadThumbnailCache();
}

void ImageViewerWindow::setOpen(bool open)
{
    open_ = open;
}

bool ImageViewerWindow::isOpen() const
{
    return open_;
}

bool ImageViewerWindow::isSupportedImageExtension(const std::string& path) const
{
    // Note: only formats stb_image can actually decode are listed here.
    // TIFF is intentionally excluded: stb_image does not support it, so
    // listing it as "supported" would let files show up in the directory
    // list and then fail to decode when opened.
    return hasExtension(path, ".png") || hasExtension(path, ".jpg") || hasExtension(path, ".jpeg") ||
           hasExtension(path, ".bmp") || hasExtension(path, ".gif") || hasExtension(path, ".tga");
}

void ImageViewerWindow::setStatus(const std::string& message, bool isError)
{
    status_message_ = message;
    status_is_error_ = isError;
}

void ImageViewerWindow::unloadTexture()
{
    if (texture_id_ != 0) {
        glDeleteTextures(1, &texture_id_);
        texture_id_ = 0;
    }
    image_width_ = 0;
    image_height_ = 0;
}

bool ImageViewerWindow::loadTextureFromFile(const std::string& path)
{
    unloadTexture();

    if (path.empty()) {
        setStatus("No image path provided.", true);
        return false;
    }

    std::error_code ec;
    std::filesystem::path fsPath(path);
    if (!std::filesystem::exists(fsPath, ec) || !std::filesystem::is_regular_file(fsPath, ec)) {
        setStatus("Missing file: " + path, true);
        return false;
    }

    if (!isSupportedImageExtension(path)) {
        setStatus("Unsupported image format: " + getFilename(path), true);
        return false;
    }

    int width = 0;
    int height = 0;
    int channels = 0;
    stbi_uc* pixels = stbi_load(path.c_str(), &width, &height, &channels, 4);
    if (pixels == nullptr) {
        setStatus("Unable to decode image: " + getFilename(path), true);
        return false;
    }

    glGenTextures(1, &texture_id_);
    glBindTexture(GL_TEXTURE_2D, texture_id_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glBindTexture(GL_TEXTURE_2D, 0);

    stbi_image_free(pixels);

    image_width_ = width;
    image_height_ = height;
    pan_offset_ = ImVec2(0.0f, 0.0f);
    rotation_deg_ = 0;
    flip_h_ = false;
    flip_v_ = false;
    // Don't compute the fit zoom here: at this point we may be running
    // outside the "ImageViewArea" child window (e.g. triggered from the
    // toolbar), so ImGui::GetContentRegionAvail() would report the wrong
    // area. Just request fit mode; the actual zoom is computed on the
    // next frame inside renderImageSurface(), where the region is correct.
    fit_mode_ = true;
    setStatus("Loaded " + getFilename(path));
    return true;
}

bool ImageViewerWindow::refreshDirectoryImages()
{
    image_paths_.clear();
    image_index_ = -1;

    if (current_directory_.empty()) {
        return false;
    }

    std::vector<std::string> entries;
    const auto status = sys::filesystem::listDirectory(current_directory_, entries);
    if (!status) {
        setStatus("Unable to list directory: " + status.message, true);
        return false;
    }

    for (const auto& entry : entries) {
        const std::string fullPath = joinPaths(current_directory_, entry);
        if (!isSupportedImageExtension(fullPath)) {
            continue;
        }

        std::error_code ec;
        std::filesystem::path fsPath(fullPath);
        if (std::filesystem::exists(fsPath, ec) && std::filesystem::is_regular_file(fsPath, ec)) {
            image_paths_.push_back(fullPath);
        }
    }

    std::sort(image_paths_.begin(), image_paths_.end());

    if (!image_paths_.empty()) {
        for (std::size_t i = 0; i < image_paths_.size(); ++i) {
            if (image_paths_[i] == current_path_) {
                image_index_ = static_cast<int>(i);
                break;
            }
        }
    }

    pruneThumbnailCache();

    return !image_paths_.empty();
}

void ImageViewerWindow::openDirectoryImage(int delta)
{
    if (image_paths_.empty()) {
        setStatus("No image files found in the current directory.", true);
        return;
    }

    if (image_index_ < 0) {
        image_index_ = 0;
    }

    const int nextIndex = image_index_ + delta;
    if (nextIndex < 0) {
        image_index_ = static_cast<int>(image_paths_.size()) - 1;
    } else if (nextIndex >= static_cast<int>(image_paths_.size())) {
        image_index_ = 0;
    } else {
        image_index_ = nextIndex;
    }

    openImage(image_paths_[image_index_]);
}

void ImageViewerWindow::fitToWindow()
{
    // Public entry point (toolbar "Fit" button, openImage()): just request
    // fit mode. The actual zoom math runs in applyFit(), called from
    // renderImageSurface() where the content region is guaranteed to be
    // the image canvas itself, not some ancestor window.
    fit_mode_ = true;
}

void ImageViewerWindow::applyFit(float areaWidth, float areaHeight)
{
    if (image_width_ <= 0 || image_height_ <= 0) {
        return;
    }

    if (areaWidth <= 0.0f || areaHeight <= 0.0f) {
        zoom_ = 1.0f;
        return;
    }

    // A 90/270 rotation swaps which source dimension maps to the on-screen
    // width vs height, so the fit calculation must use the *displayed*
    // (post-rotation) aspect ratio, not the raw decoded image dimensions.
    float effectiveWidth = static_cast<float>(image_width_);
    float effectiveHeight = static_cast<float>(image_height_);
    if (rotation_deg_ == 90 || rotation_deg_ == 270) {
        std::swap(effectiveWidth, effectiveHeight);
    }

    const float scaleX = areaWidth / effectiveWidth;
    const float scaleY = areaHeight / effectiveHeight;
    zoom_ = std::min(scaleX, scaleY);
    if (zoom_ < 0.05f) {
        zoom_ = 0.05f;
    }
}

void ImageViewerWindow::computeDisplayUVs(ImVec2 outUV[4]) const
{
    // Corner order is always TL, TR, BR, BL of the *destination* quad.
    // kBaseUV holds the "no rotation, no flip" texture coordinates for
    // those same four corners.
    static const ImVec2 kBaseUV[4] = { ImVec2(0.0f, 0.0f), ImVec2(1.0f, 0.0f),
                                        ImVec2(1.0f, 1.0f), ImVec2(0.0f, 1.0f) };

    int idx[4] = { 0, 1, 2, 3 };

    int steps = (rotation_deg_ / 90) % 4;
    if (steps < 0) {
        steps += 4;
    }
    for (int s = 0; s < steps; ++s) {
        const int rotated[4] = { idx[3], idx[0], idx[1], idx[2] };
        idx[0] = rotated[0];
        idx[1] = rotated[1];
        idx[2] = rotated[2];
        idx[3] = rotated[3];
    }

    if (flip_h_) {
        std::swap(idx[0], idx[1]);
        std::swap(idx[2], idx[3]);
    }
    if (flip_v_) {
        std::swap(idx[0], idx[3]);
        std::swap(idx[1], idx[2]);
    }

    for (int i = 0; i < 4; ++i) {
        outUV[i] = kBaseUV[idx[i]];
    }
}

void ImageViewerWindow::openImage(const std::string& path)
{
    if (path.empty()) {
        setStatus("Image path is empty.", true);
        return;
    }

    current_path_ = path;
    current_directory_ = getParentDirectory(path);

    if (!loadTextureFromFile(path)) {
        current_path_.clear();
        return;
    }

    refreshDirectoryImages();
    std::strncpy(open_path_buffer_, path.c_str(), sizeof(open_path_buffer_) - 1);
    open_path_buffer_[sizeof(open_path_buffer_) - 1] = '\0';
}

void ImageViewerWindow::renderToolbar()
{
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.5f, 0.8f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.6f, 0.9f, 1.0f));

    ImGui::InputText("Path", open_path_buffer_, sizeof(open_path_buffer_));
    ImGui::SameLine();
    if (ImGui::Button("Open")) {
        openImage(open_path_buffer_);
    }
    ImGui::SameLine();
    if (ImGui::Button("Previous")) {
        openDirectoryImage(-1);
    }
    ImGui::SameLine();
    if (ImGui::Button("Next")) {
        openDirectoryImage(1);
    }
    ImGui::SameLine();
    if (ImGui::Button("Zoom -")) {
        fit_mode_ = false;
        zoom_ = std::max(0.25f, zoom_ * 0.85f);
    }
    ImGui::SameLine();
    if (ImGui::Button("Zoom +")) {
        fit_mode_ = false;
        zoom_ = std::min(8.0f, zoom_ * 1.15f);
    }
    ImGui::SameLine();
    if (ImGui::Button("100%")) {
        fit_mode_ = false;
        zoom_ = 1.0f;
    }
    ImGui::SameLine();
    if (ImGui::Button("Fit")) {
        fitToWindow();
    }
    ImGui::SameLine();
    ImGui::Text("Zoom %.0f%%", zoom_ * 100.0f);

    if (ImGui::Button("Rotate CCW")) {
        rotation_deg_ = (rotation_deg_ + 270) % 360;
    }
    ImGui::SameLine();
    if (ImGui::Button("Rotate CW")) {
        rotation_deg_ = (rotation_deg_ + 90) % 360;
    }
    ImGui::SameLine();
    if (ImGui::Button("Flip H")) {
        flip_h_ = !flip_h_;
    }
    ImGui::SameLine();
    if (ImGui::Button("Flip V")) {
        flip_v_ = !flip_v_;
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset Transform")) {
        rotation_deg_ = 0;
        flip_h_ = false;
        flip_v_ = false;
    }

    ImGui::PopStyleColor(2);
    ImGui::Separator();
}

void ImageViewerWindow::renderImageSurface()
{
    const ImVec2 region = ImGui::GetContentRegionAvail();
    const float canvasW = std::max(1.0f, region.x);
    const float canvasH = std::max(1.0f, region.y - 20.0f);

    if (fit_mode_ && image_width_ > 0 && image_height_ > 0) {
        applyFit(canvasW, canvasH);
    }

    if (texture_id_ == 0 || image_width_ <= 0 || image_height_ <= 0) {
        const float textWidth = ImGui::CalcTextSize("No image loaded").x;
        ImGui::SetCursorPosX((canvasW - textWidth) * 0.5f);
        ImGui::SetCursorPosY((canvasH * 0.5f) - 10.0f);
        ImGui::TextUnformatted("No image loaded");
        return;
    }

    // A 90/270 rotation swaps the on-screen width/height versus the
    // decoded texture's width/height.
    float effectiveWidth = static_cast<float>(image_width_);
    float effectiveHeight = static_cast<float>(image_height_);
    if (rotation_deg_ == 90 || rotation_deg_ == 270) {
        std::swap(effectiveWidth, effectiveHeight);
    }

    const float imageDisplayWidth = effectiveWidth * zoom_;
    const float imageDisplayHeight = effectiveHeight * zoom_;
    const float drawX = (canvasW - imageDisplayWidth) * 0.5f + pan_offset_.x;
    const float drawY = (canvasH - imageDisplayHeight) * 0.5f + pan_offset_.y;

    ImGui::SetCursorPos(ImVec2(drawX, drawY));
    ImGui::InvisibleButton("ImageCanvas", ImVec2(imageDisplayWidth, imageDisplayHeight));

    const ImVec2 quadMin = ImGui::GetItemRectMin();
    const ImVec2 quadMax = ImGui::GetItemRectMax();
    const ImVec2 quadTL = quadMin;
    const ImVec2 quadTR = ImVec2(quadMax.x, quadMin.y);
    const ImVec2 quadBR = quadMax;
    const ImVec2 quadBL = ImVec2(quadMin.x, quadMax.y);

    ImVec2 uv[4];
    computeDisplayUVs(uv);

    // computeDisplayUVs() returns the identity mapping when there is no
    // rotation/flip, so a single AddImageQuad call correctly handles both
    // the transformed and untransformed case (and avoids double-drawing,
    // which would cause blending artifacts on images with alpha).
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    drawList->AddImageQuad((ImTextureID)(intptr_t)texture_id_, quadTL, quadTR, quadBR, quadBL,
                            uv[0], uv[1], uv[2], uv[3]);

    if (ImGui::IsItemHovered()) {
        const ImGuiIO& io = ImGui::GetIO();
        if (io.MouseWheel != 0.0f) {
            const float wheelFactor = io.MouseWheel > 0.0f ? 1.15f : 0.85f;
            fit_mode_ = false;
            zoom_ = std::clamp(zoom_ * wheelFactor, 0.25f, 8.0f);
            if (zoom_ < 1.0f) {
                pan_offset_ = ImVec2(0.0f, 0.0f);
            }
        }

        if (io.MouseDown[0] && !fit_mode_ && zoom_ > 1.0f) {
            pan_offset_.x += io.MouseDelta.x;
            pan_offset_.y += io.MouseDelta.y;
        }
    }
}

void ImageViewerWindow::renderStatusBar()
{
    ImGui::Separator();
    ImGui::TextUnformatted("Filename: ");
    ImGui::SameLine();
    ImGui::TextUnformatted(getFilename(current_path_).c_str());
    ImGui::SameLine();
    ImGui::Text("  W:%d H:%d  Zoom:%d%%  Path:%s",
                image_width_, image_height_, static_cast<int>(zoom_ * 100.0f), current_path_.c_str());

    if (!status_message_.empty()) {
        ImGui::Separator();
        if (status_is_error_) {
            ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.55f, 1.0f), "%s", status_message_.c_str());
        } else {
            ImGui::TextUnformatted(status_message_.c_str());
        }
    }
}

namespace {
constexpr int kThumbnailMaxDim = 96;
constexpr float kGalleryStripHeight = 96.0f;
constexpr float kThumbnailButtonSize = 80.0f;
} // namespace

void ImageViewerWindow::ensureThumbnailLoaded(const std::string& path)
{
    if (thumbnail_cache_.find(path) != thumbnail_cache_.end()) {
        return; // already loaded, or already failed and cached as such
    }

    ThumbnailEntry entry;

    int width = 0;
    int height = 0;
    int channels = 0;
    stbi_uc* pixels = stbi_load(path.c_str(), &width, &height, &channels, 4);
    if (pixels == nullptr || width <= 0 || height <= 0) {
        entry.load_failed = true;
        thumbnail_cache_.emplace(path, entry);
        if (pixels != nullptr) {
            stbi_image_free(pixels);
        }
        return;
    }

    // Downsample with simple nearest-neighbor sampling so the thumbnail
    // texture stays small; this re-decodes the file independently of the
    // full-resolution texture used by the main view.
    const float scale = static_cast<float>(kThumbnailMaxDim) / static_cast<float>(std::max(width, height));
    const int thumbW = std::max(1, static_cast<int>(static_cast<float>(width) * scale));
    const int thumbH = std::max(1, static_cast<int>(static_cast<float>(height) * scale));

    std::vector<unsigned char> thumbPixels(static_cast<std::size_t>(thumbW) * static_cast<std::size_t>(thumbH) * 4);
    for (int y = 0; y < thumbH; ++y) {
        const int srcY = std::min(height - 1, static_cast<int>(static_cast<float>(y) / scale));
        for (int x = 0; x < thumbW; ++x) {
            const int srcX = std::min(width - 1, static_cast<int>(static_cast<float>(x) / scale));
            const unsigned char* srcPixel = pixels + (static_cast<std::size_t>(srcY) * width + srcX) * 4;
            unsigned char* dstPixel = thumbPixels.data() + (static_cast<std::size_t>(y) * thumbW + x) * 4;
            std::memcpy(dstPixel, srcPixel, 4);
        }
    }
    stbi_image_free(pixels);

    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, thumbW, thumbH, 0, GL_RGBA, GL_UNSIGNED_BYTE, thumbPixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    entry.texture = texture;
    entry.width = thumbW;
    entry.height = thumbH;
    thumbnail_cache_.emplace(path, entry);
}

void ImageViewerWindow::pruneThumbnailCache()
{
    for (auto it = thumbnail_cache_.begin(); it != thumbnail_cache_.end();) {
        const bool stillPresent =
            std::find(image_paths_.begin(), image_paths_.end(), it->first) != image_paths_.end();
        if (stillPresent) {
            ++it;
            continue;
        }
        if (it->second.texture != 0) {
            GLuint texture = it->second.texture;
            glDeleteTextures(1, &texture);
        }
        it = thumbnail_cache_.erase(it);
    }
}

void ImageViewerWindow::unloadThumbnailCache()
{
    for (auto& [path, entry] : thumbnail_cache_) {
        if (entry.texture != 0) {
            GLuint texture = entry.texture;
            glDeleteTextures(1, &texture);
        }
    }
    thumbnail_cache_.clear();
}

void ImageViewerWindow::renderGalleryStrip()
{
    if (image_paths_.empty()) {
        return;
    }

    ImGui::BeginChild("GalleryStrip", ImVec2(0.0f, kGalleryStripHeight), true, ImGuiWindowFlags_HorizontalScrollbar);

    for (std::size_t i = 0; i < image_paths_.size(); ++i) {
        const std::string& path = image_paths_[i];
        ensureThumbnailLoaded(path);

        if (i > 0) {
            ImGui::SameLine();
        }

        ImGui::PushID(static_cast<int>(i));

        const bool selected = (static_cast<int>(i) == image_index_);
        if (selected) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.27f, 0.63f, 1.00f, 1.00f));
        }

        const auto it = thumbnail_cache_.find(path);
        const ImVec2 buttonSize(kThumbnailButtonSize, kThumbnailButtonSize);
        if (it != thumbnail_cache_.end() && !it->second.load_failed && it->second.texture != 0) {
            if (ImGui::ImageButton("thumb", (ImTextureID)(intptr_t)it->second.texture, buttonSize)) {
                openImage(path);
            }
        } else {
            // Decode failed or still pending; fall back to a text button
            // so the slot is still clickable.
            if (ImGui::Button(getFilename(path).c_str(), buttonSize)) {
                openImage(path);
            }
        }

        if (selected) {
            ImGui::PopStyleColor();
        }

        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", getFilename(path).c_str());
        }

        ImGui::PopID();
    }

    ImGui::EndChild();
}

void ImageViewerWindow::render()
{
    if (!open_) {
        return;
    }

    ImGui::SetNextWindowSize(size_, ImGuiCond_FirstUseEver);
    if (ImGui::Begin(title_.c_str(), &open_)) {
        renderToolbar();

        const float reservedBelow = kGalleryStripHeight + 60.0f;
        ImGui::BeginChild("ImageViewArea", ImVec2(0.0f, -reservedBelow), true);

        // Drop target: accepts a file path dropped from elsewhere in
        // NebulaOS (e.g. the file manager). The source side must call
        // ImGui::SetDragDropPayload(nebula::kFilePathDragDropPayload, ...)
        // with a null-terminated path string.
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(kFilePathDragDropPayload)) {
                const std::size_t length =
                    payload->DataSize > 0 ? static_cast<std::size_t>(payload->DataSize - 1) : 0;
                const std::string droppedPath(static_cast<const char*>(payload->Data), length);
                if (!droppedPath.empty()) {
                    openImage(droppedPath);
                }
            }
            ImGui::EndDragDropTarget();
        }

        renderImageSurface();
        ImGui::EndChild();

        renderGalleryStrip();
        renderStatusBar();
    }
    ImGui::End();
}

} // namespace nebula
