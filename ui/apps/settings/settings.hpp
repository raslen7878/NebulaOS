#pragma once

#include <string>
#include "imgui.h"
#include "nebula/ui.hpp"

namespace nebula {

class SettingsWindow : public Window {
public:
    SettingsWindow(std::string title = "Nebula Settings", float w = 760.0f, float h = 480.0f);
    ~SettingsWindow() override = default;

    void render() override;

    void setOpen(bool open);
    bool isOpen() const;
    enum class Category {
        Display,
        Appearance,
        Keyboard,
        Mouse,
        SystemInformation,
        Storage,
        Developer,
    };

private:
    Category current_category_ = Category::Display;

    // Modular render helpers
    void renderDisplayPage();
    void renderAppearancePage();
    void renderKeyboardPage();
    void renderMousePage();
    void renderSystemInformationPage();
    void renderStoragePage();
    void renderDeveloperPage();
};

} // namespace nebula
