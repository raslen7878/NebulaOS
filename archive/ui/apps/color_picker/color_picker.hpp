#pragma once

#include <string>

#include "imgui.h"
#include "nebula/ui.hpp"

namespace nebula {

class ColorPickerWindow : public Window {
public:
    ColorPickerWindow(std::string title = "Nebula Colors", float w = 560.0f, float h = 640.0f);
    ~ColorPickerWindow() override = default;

    void render() override;

    void setOpen(bool open);
    bool isOpen() const;

private:
    enum class Slot {
        Background = 0,
        Panel,
        Accent,
        Text,
        Muted,
        Success,
        Count
    };

    static const char* slotLabel(Slot slot);
    static ImVec4& slotRef(Theme& theme, Slot slot);

    void selectSlot(Slot slot);
    void rebuildShades();
    void applyToSystem();
    void revertSystem();

    void renderSlotSelector();
    void renderPicker();
    void renderShades();
    void renderCopyRow();
    void renderActions();
    void renderPersistence();
    void renderPreview();

    Slot slot_ = Slot::Accent;
    ImVec4 working_ = ImVec4(0.27f, 0.63f, 1.00f, 1.00f);
    ImVec4 shades_[9] = {};
    bool shades_dirty_ = true;

    bool live_preview_ = false;
    bool backup_valid_ = false;
    Theme backup_;

    std::string status_message_;
};

} // namespace nebula
