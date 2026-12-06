#pragma once

#include <string>
#include <unordered_map>
#include "imgui.h"
#include "nebula/ui.hpp"

namespace nebula {

class CalculatorWindow : public Window {
public:
    CalculatorWindow(std::string title = "Nebula Calculator", float w = 320.0f, float h = 460.0f);
    ~CalculatorWindow() override = default;

    void render() override;

    void setOpen(bool open);
    bool isOpen() const;

private:
    // --- Calculator state ---
    std::string display_ = "0";      // what the user currently sees typed
    std::string expression_ = "";    // running expression shown above the display (e.g. "12 +")
    double accumulator_ = 0.0;       // stored left-hand operand
    char pending_op_ = 0;            // '+', '-', '*', '/', or 0 if none
    bool start_new_input_ = true;    // whether next digit press should replace display_
    bool has_error_ = false;         // divide-by-zero / invalid state

    // --- Animation state ---
    double equals_flash_start_ = -1.0;              // ImGui::GetTime() when '=' last succeeded
    double error_shake_start_ = -1.0;                // ImGui::GetTime() when an error last occurred
    std::unordered_map<std::string, double> last_press_time_; // per-button "ripple" press timestamps

    static constexpr double kFlashDuration = 0.40;   // seconds, success flash on the display
    static constexpr double kShakeDuration = 0.35;   // seconds, error shake on the display
    static constexpr double kPressDuration = 0.18;   // seconds, per-button press glow

    // --- Internal helpers ---
    void pressDigit(char digit);
    void pressDecimalPoint();
    void pressOperator(char op);
    void pressEquals();
    void pressClear();
    void pressClearEntry();
    void pressBackspace();
    void pressToggleSign();
    void pressPercent();
    void applyPendingOperation();

    // --- Rendering helpers ---
    void renderDisplay();
    void renderKeypad();
    bool calcButton(const char* label, const ImVec4& bg, const ImVec4& bgHover, const ImVec4& bgActive,
                     const ImVec4& textColor, const ImVec2& size, bool isActive = false);
};

} // namespace nebula
