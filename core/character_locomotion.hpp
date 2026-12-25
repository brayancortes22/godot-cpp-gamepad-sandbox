#pragma once

#include "gamepad_types.hpp"

namespace aaa_input {

enum class LocomotionAnimState : uint8_t {
    Idle = 0,
    Walk = 1,
    Run = 2,
    Jump = 3,
    Dash = 4,
};

struct LocomotionConfig {
    float walk_speed = 4.5f;
    float sprint_speed = 8.2f;
    float acceleration = 28.0f;
    float deceleration = 32.0f;
    float jump_velocity = 8.4f;
    float gravity = 22.0f;
    float coyote_time_sec = 0.12f;
    float jump_buffer_sec = 0.12f;
    float dash_speed = 15.0f;
    float dash_duration_sec = 0.18f;
    float dash_cooldown_sec = 0.65f;
    float capsule_radius = 0.42f;
    float camera_distance = 5.4f;
    float camera_min_pitch_rad = -0.35f;
    float camera_max_pitch_rad = 1.05f;
};

struct CharacterState {
    Vec3 position{0.0f, 0.0f, 3.0f};
    Vec3 velocity{};
    float facing_yaw_rad = 3.14159265f;  // Facing North (-Z) toward ramp
    float camera_yaw_rad = 0.0f;
    float camera_pitch_rad = 0.34f;
    bool grounded = true;
    uint8_t air_jumps_remaining = 1;
    float coyote_timer = 0.0f;
    float jump_buffer_timer = 0.0f;
    float dash_timer = 0.0f;
    float dash_cooldown = 0.0f;
    float anim_phase = 0.0f;
    bool on_rumble_pad = false;
    LocomotionAnimState anim_state = LocomotionAnimState::Idle;
};

struct StepOutput {
    RumblePreset requested_rumble = RumblePreset::None;
    bool landed_this_frame = false;
    bool jumped_this_frame = false;
    bool dashed_this_frame = false;
};

class CharacterLocomotion {
public:
    explicit CharacterLocomotion(LocomotionConfig config = {}) noexcept;

    [[nodiscard]] StepOutput step(
        const GamepadProcessedState& input,
        const GamepadTuningConfig& tuning,
        float dt_sec) noexcept;

    void reset_to_spawn() noexcept;
    void recenter_camera() noexcept;
    [[nodiscard]] const CharacterState& state() const noexcept { return state_; }
    [[nodiscard]] const LocomotionConfig& config() const noexcept { return config_; }

private:
    LocomotionConfig config_{};
    CharacterState state_{};
};

}  // namespace aaa_input
