#include "apps/calculator/calculator.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace nebula {

CalculatorWindow::CalculatorWindow(std::string title, float w, float h)
    : Window(std::move(title), w, h)
{
}

void CalculatorWindow::setOpen(bool open)
{
    open_ = open;
}

bool CalculatorWindow::isOpen() const
{
    return open_;
}

// ---------------------------------------------------------------------------
// Calculator logic
// ---------------------------------------------------------------------------

void CalculatorWindow::pressDigit(char digit)
{
    if (has_error_) {
        pressClear();
    }

    if (start_new_input_ || display_ == "0") {
        display_ = std::string(1, digit);
        start_new_input_ = false;
    } else {
        // Avoid runaway strings
        if (display_.size() < 18) {
            display_ += digit;
        }
    }
}

void CalculatorWindow::pressDecimalPoint()
{
    if (has_error_) {
        pressClear();
    }

    if (start_new_input_) {
        display_ = "0.";
        start_new_input_ = false;
        return;
    }

    if (display_.find('.') == std::string::npos) {
        display_ += '.';
    }
}

void CalculatorWindow::applyPendingOperation()
{
    double current = 0.0;
    try {
        current = std::stod(display_);
    } catch (...) {
        current = 0.0;
    }

    if (pending_op_ == 0) {
        accumulator_ = current;
        return;
    }

    switch (pending_op_) {
    case '+':
        accumulator_ += current;
        break;
    case '-':
        accumulator_ -= current;
        break;
    case '*':
        accumulator_ *= current;
        break;
    case '/':
        if (current == 0.0) {
            has_error_ = true;
            accumulator_ = 0.0;
            error_shake_start_ = ImGui::GetTime();
        } else {
            accumulator_ /= current;
        }
        break;
    default:
        break;
    }
}

void CalculatorWindow::pressOperator(char op)
{
    if (has_error_) {
        pressClear();
    }

    applyPendingOperation();

    if (!has_error_) {
        std::ostringstream oss;
        oss.precision(10);
        oss << accumulator_;
        display_ = oss.str();

        pending_op_ = op;
        expression_ = display_ + " " + op;
        start_new_input_ = true;
    }
}

void CalculatorWindow::pressEquals()
{
    if (has_error_) {
        pressClear();
        return;
    }

    applyPendingOperation();

    if (has_error_) {
        display_ = "Error";
        error_shake_start_ = ImGui::GetTime();
    } else {
        std::ostringstream oss;
        oss.precision(10);
        oss << accumulator_;
        display_ = oss.str();
        equals_flash_start_ = ImGui::GetTime();
    }

    expression_.clear();
    pending_op_ = 0;
    start_new_input_ = true;
}

void CalculatorWindow::pressClear()
{
    display_ = "0";
    expression_.clear();
    accumulator_ = 0.0;
    pending_op_ = 0;
    start_new_input_ = true;
    has_error_ = false;
}

void CalculatorWindow::pressClearEntry()
{
    display_ = "0";
    start_new_input_ = true;
    has_error_ = false;
}

void CalculatorWindow::pressBackspace()
{
    if (has_error_) {
        pressClear();
        return;
    }
    if (start_new_input_) return;

    if (display_.size() <= 1) {
        display_ = "0";
        start_new_input_ = true;
    } else {
        display_.pop_back();
    }
}

void CalculatorWindow::pressToggleSign()
{
    if (has_error_) return;
    if (display_ == "0") return;

    if (display_.front() == '-') {
        display_.erase(display_.begin());
    } else {
        display_.insert(display_.begin(), '-');
    }
}

void CalculatorWindow::pressPercent()
{
    if (has_error_) return;

    double current = 0.0;
    try {
        current = std::stod(display_);
    } catch (...) {
        current = 0.0;
    }

    current /= 100.0;

    std::ostringstream oss;
    oss.precision(10);
    oss << current;
    display_ = oss.str();
}

// ---------------------------------------------------------------------------
// Rendering
// ---------------------------------------------------------------------------

bool CalculatorWindow::calcButton(const char* label, const ImVec4& bg, const ImVec4& bgHover,
                                   const ImVec4& bgActive, const ImVec4& textColor, const ImVec2& size,
                                   bool isActive)
{
    const nebula::Theme& theme = nebula::ui::theme::current();
    const double now = ImGui::GetTime();

    // Ripple: brighten the button briefly after it was pressed.
    ImVec4 drawBg = bg;
    auto it = last_press_time_.find(label);
    if (it != last_press_time_.end()) {
        double t = now - it->second;
        if (t >= 0.0 && t < kPressDuration) {
            float k = 1.0f - static_cast<float>(t / kPressDuration); // 1 -> 0
            drawBg = ImVec4(std::min(1.0f, drawBg.x + 0.35f * k),
                             std::min(1.0f, drawBg.y + 0.35f * k),
                             std::min(1.0f, drawBg.z + 0.35f * k),
                             drawBg.w);
        }
    }

    // Persistent highlight while this button represents the pending operator.
    if (isActive) {
        drawBg = ImVec4(std::min(1.0f, drawBg.x + 0.20f),
                         std::min(1.0f, drawBg.y + 0.20f),
                         std::min(1.0f, drawBg.z + 0.20f),
                         drawBg.w);
    }

    ImGui::PushStyleColor(ImGuiCol_Button, drawBg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, bgHover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, bgActive);
    ImGui::PushStyleColor(ImGuiCol_Text, textColor);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, theme.radius);

    // Subtle press "pop": the button shrinks by a couple of pixels the instant
    // it's clicked, giving tactile feedback even in an immediate-mode UI.
    ImVec2 drawSize = size;
    if (it != last_press_time_.end()) {
        double t = now - it->second;
        if (t >= 0.0 && t < 0.06) {
            drawSize = ImVec2(size.x - 3.0f, size.y - 3.0f);
            ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX() + 1.5f, ImGui::GetCursorPosY() + 1.5f));
        }
    }

    bool pressed = ImGui::Button(label, drawSize);
    if (pressed) {
        last_press_time_[label] = now;
    }

    ImGui::PopStyleVar();
    ImGui::PopStyleColor(4);

    return pressed;
}

void CalculatorWindow::renderDisplay()
{
    const nebula::Theme& theme = nebula::ui::theme::current();
    const double now = ImGui::GetTime();

    // Success flash: blend the panel color toward theme.success and fade out.
    ImVec4 panelColor = theme.panel;
    if (equals_flash_start_ >= 0.0) {
        double t = now - equals_flash_start_;
        if (t >= 0.0 && t < kFlashDuration) {
            float k = 1.0f - static_cast<float>(t / kFlashDuration); // 1 -> 0
            k *= 0.45f; // keep the tint subtle
            panelColor = ImVec4(theme.panel.x + (theme.success.x - theme.panel.x) * k,
                                 theme.panel.y + (theme.success.y - theme.panel.y) * k,
                                 theme.panel.z + (theme.success.z - theme.panel.z) * k,
                                 theme.panel.w);
        }
    }

    // Error shake: horizontal offset following a decaying sine wave.
    float shakeOffset = 0.0f;
    if (error_shake_start_ >= 0.0) {
        double t = now - error_shake_start_;
        if (t >= 0.0 && t < kShakeDuration) {
            float k = 1.0f - static_cast<float>(t / kShakeDuration); // 1 -> 0
            shakeOffset = std::sin(static_cast<float>(t) * 45.0f) * 6.0f * k;
        }
    }

    if (shakeOffset != 0.0f) {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + shakeOffset);
    }

    ImGui::PushStyleColor(ImGuiCol_ChildBg, panelColor);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, theme.radius);
    ImGui::BeginChild("calc_display", ImVec2(0.0f, 90.0f), true);

    // Small running-expression line
    ImGui::PushStyleColor(ImGuiCol_Text, theme.muted);
    if (!expression_.empty()) {
        ImGui::TextUnformatted(expression_.c_str());
    } else {
        ImGui::TextUnformatted(" ");
    }
    ImGui::PopStyleColor();

    // Big result line, right-aligned
    ImGui::PushStyleColor(ImGuiCol_Text, has_error_ ? ImVec4(0.90f, 0.35f, 0.35f, 1.0f) : theme.text);
    ImGui::SetWindowFontScale(1.8f);
    ImVec2 textSize = ImGui::CalcTextSize(display_.c_str());
    float avail = ImGui::GetContentRegionAvail().x;
    if (avail > textSize.x) {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail - textSize.x) - theme.padding);
    }
    ImGui::TextUnformatted(display_.c_str());
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();

    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}

void CalculatorWindow::renderKeypad()
{
    const nebula::Theme& theme = nebula::ui::theme::current();

    ImVec4 numberBg = theme.panel;
    ImVec4 numberBgHover = ImVec4(theme.panel.x + 0.05f, theme.panel.y + 0.05f, theme.panel.z + 0.05f, 1.0f);
    ImVec4 numberBgActive = ImVec4(theme.panel.x + 0.10f, theme.panel.y + 0.10f, theme.panel.z + 0.10f, 1.0f);

    ImVec4 funcBg = ImVec4(theme.muted.x * 0.35f, theme.muted.y * 0.35f, theme.muted.z * 0.35f, 1.0f);
    ImVec4 funcBgHover = ImVec4(funcBg.x + 0.08f, funcBg.y + 0.08f, funcBg.z + 0.08f, 1.0f);
    ImVec4 funcBgActive = ImVec4(funcBg.x + 0.14f, funcBg.y + 0.14f, funcBg.z + 0.14f, 1.0f);

    ImVec4 opBg = theme.accent;
    ImVec4 opBgHover = ImVec4(theme.accent.x, theme.accent.y, theme.accent.z, 0.85f);
    ImVec4 opBgActive = ImVec4(theme.accent.x, theme.accent.y, theme.accent.z, 0.70f);

    float spacing = ImGui::GetStyle().ItemSpacing.x;
    float totalWidth = ImGui::GetContentRegionAvail().x;
    float btnSize = (totalWidth - spacing * 3.0f) / 4.0f;
    ImVec2 sz(btnSize, btnSize);

    // Row 1: C, CE, backspace, /
    if (calcButton("C", funcBg, funcBgHover, funcBgActive, theme.text, sz)) pressClear();
    ImGui::SameLine();
    if (calcButton("CE", funcBg, funcBgHover, funcBgActive, theme.text, sz)) pressClearEntry();
    ImGui::SameLine();
    if (calcButton("<-", funcBg, funcBgHover, funcBgActive, theme.text, sz)) pressBackspace();
    ImGui::SameLine();
    if (calcButton("/", opBg, opBgHover, opBgActive, theme.text, sz, pending_op_ == '/')) pressOperator('/');

    // Row 2: 7 8 9 *
    if (calcButton("7", numberBg, numberBgHover, numberBgActive, theme.text, sz)) pressDigit('7');
    ImGui::SameLine();
    if (calcButton("8", numberBg, numberBgHover, numberBgActive, theme.text, sz)) pressDigit('8');
    ImGui::SameLine();
    if (calcButton("9", numberBg, numberBgHover, numberBgActive, theme.text, sz)) pressDigit('9');
    ImGui::SameLine();
    if (calcButton("*", opBg, opBgHover, opBgActive, theme.text, sz, pending_op_ == '*')) pressOperator('*');

    // Row 3: 4 5 6 -
    if (calcButton("4", numberBg, numberBgHover, numberBgActive, theme.text, sz)) pressDigit('4');
    ImGui::SameLine();
    if (calcButton("5", numberBg, numberBgHover, numberBgActive, theme.text, sz)) pressDigit('5');
    ImGui::SameLine();
    if (calcButton("6", numberBg, numberBgHover, numberBgActive, theme.text, sz)) pressDigit('6');
    ImGui::SameLine();
    if (calcButton("-", opBg, opBgHover, opBgActive, theme.text, sz, pending_op_ == '-')) pressOperator('-');

    // Row 4: 1 2 3 +
    if (calcButton("1", numberBg, numberBgHover, numberBgActive, theme.text, sz)) pressDigit('1');
    ImGui::SameLine();
    if (calcButton("2", numberBg, numberBgHover, numberBgActive, theme.text, sz)) pressDigit('2');
    ImGui::SameLine();
    if (calcButton("3", numberBg, numberBgHover, numberBgActive, theme.text, sz)) pressDigit('3');
    ImGui::SameLine();
    if (calcButton("+", opBg, opBgHover, opBgActive, theme.text, sz, pending_op_ == '+')) pressOperator('+');

    // Row 5: +/-, 0, ., =
    if (calcButton("+/-", funcBg, funcBgHover, funcBgActive, theme.text, sz)) pressToggleSign();
    ImGui::SameLine();
    if (calcButton("0", numberBg, numberBgHover, numberBgActive, theme.text, sz)) pressDigit('0');
    ImGui::SameLine();
    if (calcButton(".", numberBg, numberBgHover, numberBgActive, theme.text, sz)) pressDecimalPoint();
    ImGui::SameLine();
    if (calcButton("=", theme.success, ImVec4(theme.success.x, theme.success.y, theme.success.z, 0.85f),
                    ImVec4(theme.success.x, theme.success.y, theme.success.z, 0.70f), theme.text, sz)) {
        pressEquals();
    }

    // Row 6: % (spans naturally, kept simple/full-width)
    ImVec2 wideSz(totalWidth, btnSize);
    if (calcButton("%", funcBg, funcBgHover, funcBgActive, theme.text, wideSz)) pressPercent();
}

void CalculatorWindow::render()
{
    if (!open_) return;

    const nebula::Theme& theme = nebula::ui::theme::current();

    ImGui::SetNextWindowSize(size_, ImGuiCond_FirstUseEver);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, theme.background);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, theme.radius);

    if (!ImGui::Begin(title_.c_str(), &open_)) {
        ImGui::End();
        ImGui::PopStyleVar();
        ImGui::PopStyleColor();
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(theme.padding * 0.5f, theme.padding * 0.5f));

    renderDisplay();
    ImGui::Spacing();
    renderKeypad();

    ImGui::PopStyleVar();

    ImGui::End();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}

} // namespace nebula
