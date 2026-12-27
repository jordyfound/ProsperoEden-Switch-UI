// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <atomic>
#include <cstdint>

namespace Eden::ControllerHud {
// Lock-free, renderer-readable copy of player one's physical DualSense state.
// The input thread publishes individual scalar fields; the Vulkan renderer only loads them.
// Raw button masks and stick/trigger bytes deliberately preserve the PS5 driver's representation.
struct Snapshot {
    bool connected{};
    uint32_t buttons{};
    uint8_t left_trigger{}, right_trigger{};
    uint8_t left_x{128}, left_y{128}, right_x{128}, right_y{128};
};

inline std::atomic<bool> connected{false};
inline std::atomic<uint32_t> buttons{0};
inline std::atomic<uint32_t> triggers{0};
inline std::atomic<uint32_t> left_stick{(128u << 8) | 128u};
inline std::atomic<uint32_t> right_stick{(128u << 8) | 128u};

inline void Publish(bool is_connected, uint32_t button_mask, uint8_t left_trigger,
                    uint8_t right_trigger, uint8_t left_x, uint8_t left_y,
                    uint8_t right_x, uint8_t right_y) {
    buttons.store(is_connected ? button_mask : 0, std::memory_order_relaxed);
    triggers.store(is_connected ? (static_cast<uint32_t>(left_trigger) |
                                   (static_cast<uint32_t>(right_trigger) << 8)) : 0,
                   std::memory_order_relaxed);
    left_stick.store(is_connected ? (static_cast<uint32_t>(left_x) |
                                     (static_cast<uint32_t>(left_y) << 8)) : ((128u << 8) | 128u),
                     std::memory_order_relaxed);
    right_stick.store(is_connected ? (static_cast<uint32_t>(right_x) |
                                      (static_cast<uint32_t>(right_y) << 8)) : ((128u << 8) | 128u),
                      std::memory_order_relaxed);
    connected.store(is_connected, std::memory_order_release);
}

inline Snapshot Read() {
    Snapshot state;
    state.connected = connected.load(std::memory_order_acquire);
    state.buttons = buttons.load(std::memory_order_relaxed);
    const uint32_t trigger_state = triggers.load(std::memory_order_relaxed);
    const uint32_t left_state = left_stick.load(std::memory_order_relaxed);
    const uint32_t right_state = right_stick.load(std::memory_order_relaxed);
    state.left_trigger = static_cast<uint8_t>(trigger_state & 0xffu);
    state.right_trigger = static_cast<uint8_t>((trigger_state >> 8) & 0xffu);
    state.left_x = static_cast<uint8_t>(left_state & 0xffu);
    state.left_y = static_cast<uint8_t>((left_state >> 8) & 0xffu);
    state.right_x = static_cast<uint8_t>(right_state & 0xffu);
    state.right_y = static_cast<uint8_t>((right_state >> 8) & 0xffu);
    return state;
}
} // namespace Eden::ControllerHud
