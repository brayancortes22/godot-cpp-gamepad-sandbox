#pragma once

#include <cstdint>

namespace aaa_input {

enum class InputDeviceMode : uint8_t {
    KeyboardMouse = 0,
    Gamepad = 1,
};

enum class GamepadButton : uint16_t {
    DpadUp = 1u << 0,
    DpadDown = 1u << 1,
    DpadLeft = 1u << 2,
    DpadRight = 1u << 3,
    Start = 1u << 4,
    Back = 1u << 5,
    LeftThumb = 1u << 6,
    RightThumb = 1u << 7,
    LeftShoulder = 1u << 8,
    RightShoulder = 1u << 9,
    SouthA = 1u << 12,
    EastB = 1u << 13,
    WestX = 1u << 14,
    NorthY = 1u << 15,
};

enum class RumblePreset : uint8_t {
    None = 0,
    LightTap = 1,
    DashBurst = 2,
    HeavyLanding = 3,
    PadZonePulse = 4,
};

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct GamepadRawState {
    bool connected = false;
    uint8_t slot_index = 0;
    uint32_t packet_number = 0;
    uint16_t buttons_mask = 0;
    float left_stick_x = 0.0f;   // [-1, 1]
    float left_stick_y = 0.0f;   // [-1, 1], +Y = forward/up
    float right_stick_x = 0.0f;  // [-1, 1]
    float right_stick_y = 0.0f;  // [-1, 1], +Y = look up
    float left_trigger = 0.0f;   // [0, 1]
    float right_trigger = 0.0f;  // [0, 1]
};

struct GamepadTuningConfig {
    float left_inner_deadzone = 0.16f;
    float left_outer_deadzone = 0.95f;
    float right_inner_deadzone = 0.14f;
    float right_outer_deadzone = 0.95f;
    float move_response_curve = 1.35f;
    float look_response_curve = 2.10f;
    float trigger_threshold = 0.10f;
    float camera_yaw_speed_rad = 2.60f;
    float camera_pitch_speed_rad = 1.90f;
    bool invert_camera_y = false;
};

struct RumbleCommand {
    float low_freq_motor = 0.0f;   // [0, 1] Left/Strong motor
    float high_freq_motor = 0.0f;  // [0, 1] Right/Weak motor
    float duration_sec = 0.0f;
};

struct GamepadProcessedState {
    bool connected = false;
    uint8_t slot_index = 0;
    InputDeviceMode active_mode = InputDeviceMode::Gamepad;
    Vec2 move_axis{};
    Vec2 look_axis{};
    float left_trigger = 0.0f;
    float right_trigger = 0.0f;
    uint16_t buttons_held = 0;
    uint16_t buttons_just_pressed = 0;
    uint16_t buttons_just_released = 0;

    [[nodiscard]] bool is_held(GamepadButton btn) const noexcept {
        return (buttons_held & static_cast<uint16_t>(btn)) != 0;
    }
    [[nodiscard]] bool just_pressed(GamepadButton btn) const noexcept {
        return (buttons_just_pressed & static_cast<uint16_t>(btn)) != 0;
    }
    [[nodiscard]] bool just_released(GamepadButton btn) const noexcept {
        return (buttons_just_released & static_cast<uint16_t>(btn)) != 0;
    }
};

}  // namespace aaa_input
