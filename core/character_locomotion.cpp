#include "character_locomotion.hpp"

#include <algorithm>
#include <cmath>

#include "arena_layout.hpp"

namespace aaa_input {

namespace {

constexpr float kPi = 3.14159265359f;

float wrap_angle(float a) noexcept {
    while (a > kPi) a -= 2.0f * kPi;
    while (a < -kPi) a += 2.0f * kPi;
    return a;
}

float move_toward(float current, float target, float max_delta) noexcept {
    if (std::abs(target - current) <= max_delta) {
        return target;
    }
    return current + ((target > current) ? max_delta : -max_delta);
}

}  // namespace

CharacterLocomotion::CharacterLocomotion(LocomotionConfig config) noexcept
    : config_(config) {
    reset_to_spawn();
}

void CharacterLocomotion::reset_to_spawn() noexcept {
    state_ = CharacterState{};
}

void CharacterLocomotion::recenter_camera() noexcept {
    state_.camera_yaw_rad = wrap_angle(state_.facing_yaw_rad + kPi);
    state_.camera_pitch_rad = 0.34f;
}

StepOutput CharacterLocomotion::step(
    const GamepadProcessedState& input,
    const GamepadTuningConfig& tuning,
    float dt_sec) noexcept {
    StepOutput out{};
    const float dt = std::clamp(dt_sec, 0.0f, 0.05f);

    // 1. Right-stick third-person camera orbit (Yaw & Pitch clamped)
    state_.camera_yaw_rad = wrap_angle(
        state_.camera_yaw_rad - input.look_axis.x * tuning.camera_yaw_speed_rad * dt);
    state_.camera_pitch_rad = std::clamp(
        state_.camera_pitch_rad - input.look_axis.y * tuning.camera_pitch_speed_rad * dt,
        config_.camera_min_pitch_rad,
        config_.camera_max_pitch_rad);

    // 2. Camera-relative horizontal movement direction
    const float fwd_x = -std::sin(state_.camera_yaw_rad);
    const float fwd_z = -std::cos(state_.camera_yaw_rad);
    const float right_x = std::cos(state_.camera_yaw_rad);
    const float right_z = -std::sin(state_.camera_yaw_rad);

    Vec2 wish{
        right_x * input.move_axis.x + fwd_x * input.move_axis.y,
        right_z * input.move_axis.x + fwd_z * input.move_axis.y,
    };
    const float wish_mag = std::clamp(std::hypot(wish.x, wish.y), 0.0f, 1.0f);

    // 3. Dash on B (East)
    state_.dash_cooldown = std::max(0.0f, state_.dash_cooldown - dt);
    if (input.just_pressed(GamepadButton::EastB) && state_.dash_cooldown <= 0.0f) {
        state_.dash_timer = config_.dash_duration_sec;
        state_.dash_cooldown = config_.dash_cooldown_sec;
        const float dir_x = (wish_mag > 0.05f) ? (wish.x / wish_mag) : std::sin(state_.facing_yaw_rad);
        const float dir_z = (wish_mag > 0.05f) ? (wish.y / wish_mag) : std::cos(state_.facing_yaw_rad);
        state_.velocity.x = dir_x * config_.dash_speed;
        state_.velocity.z = dir_z * config_.dash_speed;
        out.dashed_this_frame = true;
        out.requested_rumble = RumblePreset::DashBurst;
    }

    // 4. Horizontal acceleration / sprint (LB, L3, or RT > 0.5)
    if (state_.dash_timer > 0.0f) {
        state_.dash_timer = std::max(0.0f, state_.dash_timer - dt);
    } else {
        const bool shielding = input.is_held(GamepadButton::LeftShoulder);
        const bool sprinting = !shielding &&
                               (input.is_held(GamepadButton::LeftThumb) || input.right_trigger > 0.45f);
        const float max_speed = shielding ? (config_.walk_speed * 0.55f)
                                          : (sprinting ? config_.sprint_speed : config_.walk_speed);
        const float target_vx = wish.x * max_speed;
        const float target_vz = wish.y * max_speed;
        const float rate = (wish_mag > 0.05f) ? config_.acceleration : config_.deceleration;
        state_.velocity.x = move_toward(state_.velocity.x, target_vx, rate * dt);
        state_.velocity.z = move_toward(state_.velocity.z, target_vz, rate * dt);
    }

    if (wish_mag > 0.08f) {
        const float target_yaw = std::atan2(wish.x, wish.y);
        const float diff = wrap_angle(target_yaw - state_.facing_yaw_rad);
        state_.facing_yaw_rad = wrap_angle(state_.facing_yaw_rad + diff * std::min(1.0f, 12.0f * dt));
    }

    // 5. Jump with coyote-time + jump-buffer on A (South)
    state_.coyote_timer = state_.grounded ? config_.coyote_time_sec
                                          : std::max(0.0f, state_.coyote_timer - dt);
    state_.jump_buffer_timer = input.just_pressed(GamepadButton::SouthA)
                                   ? config_.jump_buffer_sec
                                   : std::max(0.0f, state_.jump_buffer_timer - dt);

    if (state_.jump_buffer_timer > 0.0f && state_.coyote_timer > 0.0f) {
        state_.velocity.y = config_.jump_velocity;
        state_.grounded = false;
        state_.coyote_timer = 0.0f;
        state_.jump_buffer_timer = 0.0f;
        out.jumped_this_frame = true;
        if (out.requested_rumble == RumblePreset::None) {
            out.requested_rumble = RumblePreset::LightTap;
        }
    } else if (input.just_pressed(GamepadButton::SouthA) && !state_.grounded && state_.air_jumps_remaining > 0) {
        state_.velocity.y = config_.jump_velocity * 0.92f;
        state_.air_jumps_remaining -= 1;
        out.jumped_this_frame = true;
        out.requested_rumble = RumblePreset::LightTap;
    }

    // 6. Integrate motion + arena collisions
    const bool was_grounded = state_.grounded;
    const float prev_vy = state_.velocity.y;
    state_.velocity.y -= config_.gravity * dt;

    state_.position.x += state_.velocity.x * dt;
    state_.position.z += state_.velocity.z * dt;
    ArenaLayout::resolve_horizontal_collisions(state_.position, config_.capsule_radius);

    state_.position.y += state_.velocity.y * dt;
    const float support_y = ArenaLayout::sample_support_height(
        state_.position.x, state_.position.z, state_.position.y, config_.capsule_radius);

    if (state_.position.y <= support_y) {
        state_.position.y = support_y;
        state_.velocity.y = 0.0f;
        state_.grounded = true;
        state_.air_jumps_remaining = 1;
        if (!was_grounded && prev_vy < -6.0f) {
            out.landed_this_frame = true;
            out.requested_rumble = RumblePreset::HeavyLanding;
        }
    } else {
        state_.grounded = false;
    }

    // 7. Rumble zone pad (Y button is now handled by GameplayActions Tactical Scan)
    const bool now_on_pad = ArenaLayout::is_inside_rumble_pad(state_.position);
    if (now_on_pad && !state_.on_rumble_pad && out.requested_rumble == RumblePreset::None) {
        out.requested_rumble = RumblePreset::PadZonePulse;
    }
    state_.on_rumble_pad = now_on_pad;

    // 8. Animation state selection
    const float horiz_speed = std::hypot(state_.velocity.x, state_.velocity.z);
    if (state_.dash_timer > 0.0f) {
        state_.anim_state = LocomotionAnimState::Dash;
    } else if (!state_.grounded) {
        state_.anim_state = LocomotionAnimState::Jump;
    } else if (horiz_speed > config_.walk_speed * 1.15f) {
        state_.anim_state = LocomotionAnimState::Run;
    } else if (horiz_speed > 0.25f) {
        state_.anim_state = LocomotionAnimState::Walk;
    } else {
        state_.anim_state = LocomotionAnimState::Idle;
    }
    state_.anim_phase += dt * (1.8f + horiz_speed * 1.4f);

    return out;
}

}  // namespace aaa_input
