#include "gamepad_normalizer.hpp"

#include <algorithm>
#include <cmath>

namespace aaa_input {

namespace {

float clamp01(float v) noexcept {
    return std::clamp(v, 0.0f, 1.0f);
}

}  // namespace

GamepadNormalizer::GamepadNormalizer(GamepadTuningConfig config) noexcept
    : config_(config) {}

void GamepadNormalizer::set_config(const GamepadTuningConfig& config) noexcept {
    config_ = config;
}

const GamepadTuningConfig& GamepadNormalizer::config() const noexcept {
    return config_;
}

Vec2 GamepadNormalizer::apply_scaled_radial_deadzone(
    Vec2 raw,
    float inner_deadzone,
    float outer_deadzone,
    float response_curve) noexcept {
    const float mag = std::hypot(raw.x, raw.y);
    const float safe_inner = std::clamp(inner_deadzone, 0.0f, 0.90f);
    const float safe_outer = std::clamp(outer_deadzone, safe_inner + 0.05f, 1.0f);

    if (mag <= safe_inner || mag <= 1e-6f) {
        return {0.0f, 0.0f};
    }

    const float normalized = clamp01((mag - safe_inner) / (safe_outer - safe_inner));
    const float curved = std::pow(normalized, std::max(response_curve, 0.1f));
    const float scale = curved / mag;
    return {raw.x * scale, raw.y * scale};
}

float GamepadNormalizer::apply_trigger_deadzone(float raw, float threshold) noexcept {
    const float clamped = clamp01(raw);
    const float safe_thresh = std::clamp(threshold, 0.0f, 0.90f);
    if (clamped <= safe_thresh) {
        return 0.0f;
    }
    return clamp01((clamped - safe_thresh) / (1.0f - safe_thresh));
}

RumbleCommand GamepadNormalizer::preset_to_rumble(RumblePreset preset) noexcept {
    switch (preset) {
        case RumblePreset::LightTap:
            return {0.15f, 0.45f, 0.08f};
        case RumblePreset::DashBurst:
            return {0.55f, 0.80f, 0.16f};
        case RumblePreset::HeavyLanding:
            return {0.85f, 0.35f, 0.20f};
        case RumblePreset::PadZonePulse:
            return {0.30f, 0.30f, 0.12f};
        case RumblePreset::None:
        default:
            return {0.0f, 0.0f, 0.0f};
    }
}

GamepadProcessedState GamepadNormalizer::process(
    const GamepadRawState& raw,
    bool keyboard_activity_detected) noexcept {
    GamepadProcessedState out{};
    out.connected = raw.connected;
    out.slot_index = raw.slot_index;

    if (!raw.connected) {
        out.buttons_just_released = prev_buttons_mask_;
        prev_buttons_mask_ = 0;
        if (keyboard_activity_detected) {
            active_mode_ = InputDeviceMode::KeyboardMouse;
        }
        out.active_mode = active_mode_;
        return out;
    }

    out.move_axis = apply_scaled_radial_deadzone(
        {raw.left_stick_x, raw.left_stick_y},
        config_.left_inner_deadzone,
        config_.left_outer_deadzone,
        config_.move_response_curve);

    Vec2 look = apply_scaled_radial_deadzone(
        {raw.right_stick_x, raw.right_stick_y},
        config_.right_inner_deadzone,
        config_.right_outer_deadzone,
        config_.look_response_curve);
    if (config_.invert_camera_y) {
        look.y = -look.y;
    }
    out.look_axis = look;

    out.left_trigger = apply_trigger_deadzone(raw.left_trigger, config_.trigger_threshold);
    out.right_trigger = apply_trigger_deadzone(raw.right_trigger, config_.trigger_threshold);

    out.buttons_held = raw.buttons_mask;
    out.buttons_just_pressed = static_cast<uint16_t>(raw.buttons_mask & ~prev_buttons_mask_);
    out.buttons_just_released = static_cast<uint16_t>(~raw.buttons_mask & prev_buttons_mask_);
    prev_buttons_mask_ = raw.buttons_mask;

    const bool has_gamepad_activity =
        out.buttons_held != 0 ||
        std::hypot(out.move_axis.x, out.move_axis.y) > 0.01f ||
        std::hypot(out.look_axis.x, out.look_axis.y) > 0.01f ||
        out.left_trigger > 0.01f ||
        out.right_trigger > 0.01f;

    if (has_gamepad_activity) {
        active_mode_ = InputDeviceMode::Gamepad;
    } else if (keyboard_activity_detected) {
        active_mode_ = InputDeviceMode::KeyboardMouse;
    }
    out.active_mode = active_mode_;
    return out;
}

void GamepadNormalizer::reset() noexcept {
    prev_buttons_mask_ = 0;
}

}  // namespace aaa_input
