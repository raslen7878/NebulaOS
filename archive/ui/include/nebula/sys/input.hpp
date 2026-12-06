#pragma once

#include "nebula/sys/common.hpp"

namespace nebula {
namespace sys {
namespace input {

struct InputState {
    bool keyboard_active = false;
    bool mouse_active = false;
    bool touch_active = false;
    std::uint32_t modifiers = 0;
};

Status state(InputState& state);

} // namespace input
} // namespace sys
} // namespace nebula
