// SPDX-License-Identifier: GPL-3.0-or-later
#include "controller_hud.h"

#include <cassert>

int main() {
    using Eden::ControllerHud::Publish;
    using Eden::ControllerHud::Read;

    constexpr uint32_t expected_buttons = Eden::ControllerHud::A | Eden::ControllerHud::DpadUp |
        Eden::ControllerHud::ZR | Eden::ControllerHud::Plus;
    Publish(true, expected_buttons, 17, 231, 0, 255, 128, 128);
    const auto active = Read();
    assert(active.connected);
    assert(active.buttons == expected_buttons);
    assert((active.buttons & Eden::ControllerHud::A) != 0);
    assert((active.buttons & Eden::ControllerHud::DpadUp) != 0);
    assert((active.buttons & Eden::ControllerHud::ZR) != 0);
    assert((active.buttons & Eden::ControllerHud::Plus) != 0);
    assert(active.left_trigger == 17 && active.right_trigger == 231);
    assert(active.left_x == 0 && active.left_y == 255);
    assert(active.right_x == 128 && active.right_y == 128);

    const auto constants = Eden::ControllerHud::MakePushConstants(active, 360.0f, 180.0f,
                                                                    24.0f, 32.0f, 1.0f);
    assert(sizeof(constants) == 48);
    assert(constants.viewport_width == 360.0f && constants.viewport_height == 180.0f);
    assert(constants.origin_x == 24.0f && constants.origin_y == 32.0f);
    assert(constants.buttons == expected_buttons);
    assert((constants.triggers & 0xffu) == 17u);
    assert(((constants.triggers >> 8) & 0xffu) == 231u);
    assert(constants.sticks[0] == 0.0f && constants.sticks[1] == 1.0f);

    Publish(false, 0xffffffffu, 255, 255, 0, 0, 0, 0);
    const auto disconnected = Read();
    assert(!disconnected.connected);
    assert(disconnected.buttons == 0);
    assert(disconnected.left_trigger == 0 && disconnected.right_trigger == 0);
    assert(disconnected.left_x == 128 && disconnected.left_y == 128);
    assert(disconnected.right_x == 128 && disconnected.right_y == 128);
}
