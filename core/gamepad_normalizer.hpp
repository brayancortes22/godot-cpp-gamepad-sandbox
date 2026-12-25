#pragma once

#include "gamepad_types.hpp"

namespace aaa_input {

class GamepadNormalizer {
public:
    explicit GamepadNormalizer(GamepadTuningConfig config = {}) noexcept;

    void set_config(const GamepadTuningConfig& config) noexcept;
    [[nodiscard]] const GamepadTuningConfig& config() const noexcept;

    [[nodiscard]] static Vec2 apply_scaled_radial_deadzone(
        Vec2 raw,
        float inner_deadzone,
        float outer_deadzone,
        float response_curve) noexcept;

    [[nodiscard]] static float apply_trigger_deadzone(
        float raw,
        float threshold) noexcept;

    [[nodiscard]] static RumbleCommand preset_to_rumble(RumblePreset preset) noexcept;

    [[nodiscard]] GamepadProcessedState process(
        const GamepadRawState& raw,
        bool keyboard_activity_detected = false) noexcept;

    void reset() noexcept;

private:
    GamepadTuningConfig config_{};
    uint16_t prev_buttons_mask_ = 0;
    InputDeviceMode active_mode_ = InputDeviceMode::Gamepad;
};

}  // namespace aaa_input
