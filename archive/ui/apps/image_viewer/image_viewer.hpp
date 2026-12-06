#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "GL/gl.h"
#include "imgui.h"
#include "nebula/sys/filesystem.hpp"
#include "nebula/ui.hpp"

namespace nebula {

// Drag & drop payload id used to accept a file path dropped onto the
// image viewer (e.g. from the file manager). Any drag source that wants
// to hand a path to the image viewer should call:
//   ImGui::SetDragDropPayload(nebula::kFilePathDragDropPayload,
//                              path.c_str(), path.size() + 1);
// (include the terminating '\0' in the size).
inline constexpr const char* kFilePathDragDropPayload = "NEBULA_FILE_PATH";

class ImageViewerWindow : public Window {
public:
    ImageViewerWindow(std::string title = "Nebula Image Viewer", float w = 900.0f, float h = 650.0f);
    ~ImageViewerWindow() override;

    void render() override;

    void setOpen(bool open);
    bool isOpen() const;

    void openImage(const std::string& path);

private:
    struct ThumbnailEntry {
        GLuint texture = 0;
        int width = 0;
        int height = 0;
        bool load_failed = false;
    };

    bool isSupportedImageExtension(const std::string& path) const;
    bool loadTextureFromFile(const std::string& path);
    void unloadTexture();
    void setStatus(const std::string& message, bool isError = false);
    bool refreshDirectoryImages();
    void openDirectoryImage(int delta);
    void fitToWindow();
    void applyFit(float areaWidth, float areaHeight);
    void computeDisplayUVs(ImVec2 outUV[4]) const;
    void renderToolbar();
    void renderImageSurface();
    void renderGalleryStrip();
    void renderStatusBar();
    void ensureThumbnailLoaded(const std::string& path);
    void pruneThumbnailCache();
    void unloadThumbnailCache();

    std::string current_path_;
    std::string current_directory_;
    std::vector<std::string> image_paths_;
    int image_index_ = -1;
    int image_width_ = 0;
    int image_height_ = 0;
    float zoom_ = 1.0f;
    bool fit_mode_ = true;
    bool status_is_error_ = false;
    std::string status_message_;

    // Rotate & flip transform applied on top of the loaded texture.
    // rotation_deg_ is always one of 0 / 90 / 180 / 270 (clockwise).
    int rotation_deg_ = 0;
    bool flip_h_ = false;
    bool flip_v_ = false;

    // Gallery strip: lazily-loaded, downsampled thumbnail textures keyed
    // by file path, so they survive directory refreshes without needing
    // to be redecoded every time.
    std::unordered_map<std::string, ThumbnailEntry> thumbnail_cache_;

    GLuint texture_id_ = 0;
    char open_path_buffer_[512] = {};
    ImVec2 pan_offset_ = ImVec2(0.0f, 0.0f);
};

} // namespace nebula
