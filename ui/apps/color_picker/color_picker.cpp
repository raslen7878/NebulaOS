#include "apps/color_picker/color_picker.hpp"

#include "apps/color_picker/theme_store.hpp"

#include <algorithm>
#include <cstdio>

namespace nebula {

namespace {

float clamp01(float v)
{
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

float lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}

std::string toHex(const ImVec4& c)
{
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "#%02X%02X%02X",
        static_cast<int>(clamp01(c.x) * 255.0f + 0.5f),
        static_cast<int>(clamp01(c.y) * 255.0f + 0.5f),
        static_cast<int>(clamp01(c.z) * 255.0f + 0.5f));
    return std::string(buffer);
}

std::string toRgb(const ImVec4& c)
{
    char buffer[40];
    std::snprintf(buffer, sizeof(buffer), "rgb(%d, %d, %d)",
        static_cast<int>(clamp01(c.x) * 255.0f + 0.5f),
        static_cast<int>(clamp01(c.y) * 255.0f + 0.5f),
        static_cast<int>(clamp01(c.z) * 255.0f + 0.5f));
    return std::string(buffer);
}

std::string toImVec4(const ImVec4& c)
{
    char buffer[72];
    std::snprintf(buffer, sizeof(buffer), "ImVec4(%.2ff, %.2ff, %.2ff, %.2ff)",
        c.x, c.y, c.z, c.w);
    return std::string(buffer);
}

// Builds a 9-step ramp around the base color: index 4 is the base itself,
// lower indices are darker, higher indices are lighter and less saturated.
void buildRamp(const ImVec4& base, ImVec4* out, int count)
{
    float h = 0.0f;
    float s = 0.0f;
    float v = 0.0f;
    ImGui::ColorConvertRGBtoHSV(base.x, base.y, base.z, h, s, v);

    const int middle = count / 2;
    for (int i = 0; i < count; ++i) {
        float shadeS = s;
        float shadeV = v;

        if (i < middle) {
            const float t = static_cast<float>(middle - i) / static_cast<float>(middle);
            shadeV = lerp(v, 0.10f, t);
            shadeS = lerp(s, std::min(1.0f, s + 0.10f), t);
        } else if (i > middle) {
            const float t = static_cast<float>(i - middle) / static_cast<float>(count - 1 - middle);
            shadeV = lerp(v, 1.00f, t);
            shadeS = lerp(s, 0.05f, t);
        }

        float r = 0.0f;
        float g = 0.0f;
        float b = 0.0f;
        ImGui::ColorConvertHSVtoRGB(h, clamp01(shadeS), clamp01(shadeV), r, g, b);
        out[i] = ImVec4(r, g, b, base.w);
    }
}

void copyButton(const char* label, const std::string& value, std::string& status)
{
    if (ImGui::Button(label, ImVec2(0.0f, 0.0f))) {
        ImGui::SetClipboardText(value.c_str());
        status = "Copied: " + value;
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", value.c_str());
    }
}

} // namespace

ColorPickerWindow::ColorPickerWindow(std::string title, float w, float h)
    : Window(std::move(title), w, h)
{
    working_ = slotRef(ui::theme::current(), slot_);
    shades_dirty_ = true;
    status_message_ = "Pick a color, then Copy or Apply.";
}

void ColorPickerWindow::setOpen(bool open)
{
    open_ = open;
}

bool ColorPickerWindow::isOpen() const
{
    return open_;
}

const char* ColorPickerWindow::slotLabel(Slot slot)
{
    switch (slot) {
    case Slot::Background: return "Background";
    case Slot::Panel:      return "Panel";
    case Slot::Accent:     return "Accent";
    case Slot::Text:       return "Text";
    case Slot::Muted:      return "Muted text";
    case Slot::Success:    return "Success";
    default:               return "Unknown";
    }
}

ImVec4& ColorPickerWindow::slotRef(Theme& theme, Slot slot)
{
    switch (slot) {
    case Slot::Background: return theme.background;
    case Slot::Panel:      return theme.panel;
    case Slot::Accent:     return theme.accent;
    case Slot::Text:       return theme.text;
    case Slot::Muted:      return theme.muted;
    case Slot::Success:    return theme.success;
    default:               return theme.accent;
    }
}

void ColorPickerWindow::selectSlot(Slot slot)
{
    slot_ = slot;
    working_ = slotRef(ui::theme::current(), slot_);
    shades_dirty_ = true;
}

void ColorPickerWindow::rebuildShades()
{
    buildRamp(working_, shades_, 9);
    shades_dirty_ = false;
}

void ColorPickerWindow::applyToSystem()
{
    Theme& theme = ui::theme::current();

    if (!backup_valid_) {
        backup_ = theme;
        backup_valid_ = true;
    }

    slotRef(theme, slot_) = working_;
    theme.apply();
    status_message_ = std::string(slotLabel(slot_)) + " applied: " + toHex(working_);
}

void ColorPickerWindow::revertSystem()
{
    if (!backup_valid_) {
        status_message_ = "Nothing to revert.";
        return;
    }

    Theme& theme = ui::theme::current();
    theme = backup_;
    theme.apply();
    backup_valid_ = false;
    working_ = slotRef(theme, slot_);
    shades_dirty_ = true;
    status_message_ = "Theme reverted.";
}

void ColorPickerWindow::renderSlotSelector()
{
    ImGui::TextUnformatted("Theme element:");

    if (ImGui::BeginCombo("##ThemeSlot", slotLabel(slot_))) {
        for (int i = 0; i < static_cast<int>(Slot::Count); ++i) {
            const Slot slot = static_cast<Slot>(i);
            const bool selected = (slot == slot_);

            ImGui::ColorButton("##SlotSwatch",
                slotRef(ui::theme::current(), slot),
                ImGuiColorEditFlags_NoTooltip,
                ImVec2(16.0f, 16.0f));
            ImGui::SameLine();

            if (ImGui::Selectable(slotLabel(slot), selected)) {
                selectSlot(slot);
            }
            if (selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }

    ImGui::SameLine();
    if (ImGui::Button("Load current", ImVec2(110.0f, 0.0f))) {
        selectSlot(slot_);
        status_message_ = "Loaded current value.";
    }
}

void ColorPickerWindow::renderPicker()
{
    const ImGuiColorEditFlags flags =
        ImGuiColorEditFlags_AlphaBar
        | ImGuiColorEditFlags_DisplayRGB
        | ImGuiColorEditFlags_DisplayHex
        | ImGuiColorEditFlags_PickerHueBar;

    if (ImGui::ColorPicker4("##Picker", &working_.x, flags)) {
        shades_dirty_ = true;
    }
}

void ColorPickerWindow::renderShades()
{
    if (shades_dirty_) {
        rebuildShades();
    }

    ImGui::TextUnformatted("Shades (click to pick, right-click to copy hex):");

    const float swatch = 40.0f;
    for (int i = 0; i < 9; ++i) {
        ImGui::PushID(i);

        char id[16];
        std::snprintf(id, sizeof(id), "##Shade%d", i);

        if (ImGui::ColorButton(id, shades_[i],
                ImGuiColorEditFlags_NoTooltip,
                ImVec2(swatch, swatch))) {
            working_ = shades_[i];
            shades_dirty_ = true;
        }

        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", toHex(shades_[i]).c_str());
            if (ImGui::IsMouseClicked(1)) {
                ImGui::SetClipboardText(toHex(shades_[i]).c_str());
                status_message_ = "Copied: " + toHex(shades_[i]);
            }
        }

        ImGui::PopID();
        if (i < 8) {
            ImGui::SameLine();
        }
    }
}

void ColorPickerWindow::renderCopyRow()
{
    ImGui::TextUnformatted("Copy as:");
    ImGui::SameLine();

    copyButton("HEX", toHex(working_), status_message_);
    ImGui::SameLine();
    copyButton("RGB", toRgb(working_), status_message_);
    ImGui::SameLine();
    copyButton("ImVec4", toImVec4(working_), status_message_);
}

void ColorPickerWindow::renderActions()
{
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.5f, 0.8f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.6f, 0.9f, 1.0f));
    if (ImGui::Button("Apply to system", ImVec2(140.0f, 0.0f))) {
        applyToSystem();
    }
    ImGui::PopStyleColor(2);

    ImGui::SameLine();
    if (ImGui::Button("Revert", ImVec2(90.0f, 0.0f))) {
        revertSystem();
    }

    ImGui::SameLine();
    if (ImGui::Checkbox("Live preview", &live_preview_)) {
        if (live_preview_ && !backup_valid_) {
            backup_ = ui::theme::current();
            backup_valid_ = true;
        }
    }
}

void ColorPickerWindow::renderPersistence()
{
    if (ImGui::Button("Save theme", ImVec2(110.0f, 0.0f))) {
        sys::Status status = theme_store::save(ui::theme::current());
        status_message_ = status
            ? std::string("Saved to ") + theme_store::kDefaultPath
            : "Save failed: " + status.message;
    }

    ImGui::SameLine();
    if (ImGui::Button("Load theme", ImVec2(110.0f, 0.0f))) {
        Theme& theme = ui::theme::current();
        if (!backup_valid_) {
            backup_ = theme;
            backup_valid_ = true;
        }

        sys::Status status = theme_store::load(theme);
        if (status) {
            theme.apply();
            working_ = slotRef(theme, slot_);
            shades_dirty_ = true;
            status_message_ = "Theme loaded from disk.";
        } else {
            status_message_ = "Load failed: " + status.message;
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("Defaults", ImVec2(90.0f, 0.0f))) {
        Theme& theme = ui::theme::current();
        if (!backup_valid_) {
            backup_ = theme;
            backup_valid_ = true;
        }

        theme = Theme{};
        theme.apply();
        working_ = slotRef(theme, slot_);
        shades_dirty_ = true;
        status_message_ = "Reset to built-in defaults.";
    }
}

void ColorPickerWindow::renderPreview()
{
    Theme& theme = ui::theme::current();

    ImGui::Separator();
    ImGui::TextUnformatted("Theme preview:");

    for (int i = 0; i < static_cast<int>(Slot::Count); ++i) {
        const Slot slot = static_cast<Slot>(i);

        ImGui::PushID(100 + i);
        ImGui::ColorButton("##PreviewSwatch",
            slotRef(theme, slot),
            ImGuiColorEditFlags_NoTooltip,
            ImVec2(28.0f, 20.0f));
        ImGui::PopID();

        ImGui::SameLine();
        ImGui::TextUnformatted(slotLabel(slot));

        if (i < static_cast<int>(Slot::Count) - 1) {
            ImGui::SameLine();
            ImGui::Dummy(ImVec2(12.0f, 0.0f));
            ImGui::SameLine();
        }
    }
}

void ColorPickerWindow::render()
{
    if (!open_) {
        return;
    }

    ImGui::SetNextWindowSize(size_, ImGuiCond_FirstUseEver);
    if (ImGui::Begin(title_.c_str(), &open_)) {
        renderSlotSelector();
        ImGui::Separator();

        renderPicker();
        ImGui::Spacing();

        renderShades();
        ImGui::Spacing();

        renderCopyRow();
        ImGui::Spacing();

        renderActions();
        ImGui::Spacing();

        renderPersistence();
        renderPreview();

        ImGui::Separator();
        ImGui::TextUnformatted(status_message_.c_str());
    }
    ImGui::End();

    // Live preview writes the working color into the shared theme every frame.
    if (live_preview_) {
        Theme& theme = ui::theme::current();
        slotRef(theme, slot_) = working_;
        theme.apply();
    }
}

} // namespace nebula
