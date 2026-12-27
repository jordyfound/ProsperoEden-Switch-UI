// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <atomic>
#include <cstdint>
#include <cstddef>

namespace Eden::ControllerHud {
// Lock-free, renderer-readable copy of player one's physical DualSense state.
// A sequence counter makes each read a coherent sample without taking a renderer-side lock.
// Button bits are a stable, renderer-facing Nintendo-style layout, independent of PS5 SDK masks.
enum Button : uint32_t {
    A = 1u << 0, B = 1u << 1, X = 1u << 2, Y = 1u << 3,
    DpadLeft = 1u << 4, DpadUp = 1u << 5, DpadRight = 1u << 6, DpadDown = 1u << 7,
    L = 1u << 8, R = 1u << 9, ZL = 1u << 10, ZR = 1u << 11,
    LeftStickClick = 1u << 12, RightStickClick = 1u << 13,
    Plus = 1u << 14, Minus = 1u << 15
};
struct Snapshot {
    bool connected{};
    uint32_t buttons{};
    uint8_t left_trigger{}, right_trigger{};
    uint8_t left_x{128}, left_y{128}, right_x{128}, right_y{128};
};

// Explicit std430-compatible layout for the dedicated Vulkan controller pipeline.
// vec4 sticks starts at byte 32; total push-constant size is 48 bytes.
struct alignas(16) PushConstants {
    float viewport_width{};
    float viewport_height{};
    float origin_x{};
    float origin_y{};
    float scale{1.0f};
    uint32_t buttons{};
    uint32_t triggers{};
    uint32_t padding{};
    float sticks[4]{0.5f, 0.5f, 0.5f, 0.5f};
};
static_assert(sizeof(PushConstants) == 48);
static_assert(offsetof(PushConstants, sticks) == 32);

inline PushConstants MakePushConstants(const Snapshot& state, float viewport_width,
                                       float viewport_height, float origin_x,
                                       float origin_y, float scale = 1.0f) {
    PushConstants constants{};
    constants.viewport_width = viewport_width;
    constants.viewport_height = viewport_height;
    constants.origin_x = origin_x;
    constants.origin_y = origin_y;
    constants.scale = scale;
    constants.buttons = state.connected ? state.buttons : 0;
    constants.triggers = state.connected
        ? static_cast<uint32_t>(state.left_trigger) |
          (static_cast<uint32_t>(state.right_trigger) << 8)
        : 0;
    constexpr float divisor = 255.0f;
    constants.sticks[0] = state.connected ? state.left_x / divisor : 0.5f;
    constants.sticks[1] = state.connected ? state.left_y / divisor : 0.5f;
    constants.sticks[2] = state.connected ? state.right_x / divisor : 0.5f;
    constants.sticks[3] = state.connected ? state.right_y / divisor : 0.5f;
    return constants;
}

inline std::atomic<uint32_t> sequence{0};
inline std::atomic<bool> connected{false};
inline std::atomic<uint32_t> buttons{0};
inline std::atomic<uint32_t> triggers{0};
inline std::atomic<uint32_t> left_stick{(128u << 8) | 128u};
inline std::atomic<uint32_t> right_stick{(128u << 8) | 128u};

// There is one publisher: player one's input polling thread.
inline void Publish(bool is_connected, uint32_t button_mask, uint8_t left_trigger,
                    uint8_t right_trigger, uint8_t left_x, uint8_t left_y,
                    uint8_t right_x, uint8_t right_y) {
    sequence.fetch_add(1, std::memory_order_acq_rel); // odd: write in progress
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
    connected.store(is_connected, std::memory_order_relaxed);
    sequence.fetch_add(1, std::memory_order_release); // even: complete sample
}

inline Snapshot Read() {
    Snapshot state;
    for (;;) {
        const uint32_t before = sequence.load(std::memory_order_acquire);
        if (before & 1u) continue;
        state.connected = connected.load(std::memory_order_relaxed);
        state.buttons = buttons.load(std::memory_order_relaxed);
        const uint32_t trigger_state = triggers.load(std::memory_order_relaxed);
        const uint32_t left_state = left_stick.load(std::memory_order_relaxed);
        const uint32_t right_state = right_stick.load(std::memory_order_relaxed);
        // Keep the sample loads before the validation read on weakly ordered CPUs too.
        std::atomic_thread_fence(std::memory_order_acquire);
        const uint32_t after = sequence.load(std::memory_order_relaxed);
        if (before != after) continue;
        state.left_trigger = static_cast<uint8_t>(trigger_state & 0xffu);
        state.right_trigger = static_cast<uint8_t>((trigger_state >> 8) & 0xffu);
        state.left_x = static_cast<uint8_t>(left_state & 0xffu);
        state.left_y = static_cast<uint8_t>((left_state >> 8) & 0xffu);
        state.right_x = static_cast<uint8_t>(right_state & 0xffu);
        state.right_y = static_cast<uint8_t>((right_state >> 8) & 0xffu);
        return state;
    }
}
} // namespace Eden::ControllerHud
