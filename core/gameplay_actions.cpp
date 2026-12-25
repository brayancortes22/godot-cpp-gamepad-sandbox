#include "gameplay_actions.hpp"

#include <algorithm>
#include <cmath>

#include "arena_layout.hpp"

namespace aaa_input {

GameplayActions::GameplayActions() noexcept {
    reset_all();
}

void GameplayActions::respawn_targets() noexcept {
    state_.targets = {{
        {{0.0f, 3.0f, -14.0f}, true, 0.0f},   // On North elevated deck
        {{8.0f, 1.8f, 2.0f}, true, 0.0f},     // Above Jump Platform 1
        {{-7.0f, 2.5f, -2.0f}, true, 0.0f},   // Above West Cover 1
        {{5.0f, 2.3f, 9.0f}, true, 0.0f},     // Above South Cover 3
    }};
}

void GameplayActions::reset_all() noexcept {
    state_ = GameplayActionsState{};
    respawn_targets();
}

std::array<float, 3> GameplayActions::element_rgb(ElementMode mode) noexcept {
    switch (mode) {
        case ElementMode::SolarOrange: return {0.98f, 0.48f, 0.14f};
        case ElementMode::BioGreen:    return {0.18f, 0.92f, 0.48f};
        case ElementMode::VoidViolet:  return {0.72f, 0.34f, 0.98f};
        case ElementMode::PlasmaCyan:
        default:                       return {0.12f, 0.88f, 0.96f};
    }
}

const char* GameplayActions::element_name(ElementMode mode) noexcept {
    switch (mode) {
        case ElementMode::SolarOrange: return "SOLAR";
        case ElementMode::BioGreen:    return "BIO";
        case ElementMode::VoidViolet:  return "VOID";
        case ElementMode::PlasmaCyan:
        default:                       return "PLASMA";
    }
}

const char* GameplayActions::camera_preset_name(CameraPreset preset) noexcept {
    switch (preset) {
        case CameraPreset::CloseShoulder: return "CAM:CLOSE";
        case CameraPreset::TacticalHigh:  return "CAM:HIGH";
        case CameraPreset::Standard:
        default:                          return "CAM:STD";
    }
}

void GameplayActions::spawn_projectile(const CharacterState& ch) noexcept {
    const float cos_p = std::cos(ch.camera_pitch_rad * 0.45f);
    const float dir_x = -std::sin(ch.camera_yaw_rad) * cos_p;
    const float dir_y = -std::sin(ch.camera_pitch_rad * 0.45f) + 0.04f;
    const float dir_z = -std::cos(ch.camera_yaw_rad) * cos_p;
    const float len = std::max(1e-4f, std::sqrt(dir_x * dir_x + dir_y * dir_y + dir_z * dir_z));

    Projectile p{};
    p.position = {ch.position.x + (dir_x / len) * 0.7f, ch.position.y + 1.35f, ch.position.z + (dir_z / len) * 0.7f};
    p.velocity = {(dir_x / len) * 24.0f, (dir_y / len) * 24.0f, (dir_z / len) * 24.0f};
    p.ttl_sec = 1.6f;
    p.element = state_.element;
    if (state_.projectiles.size() >= 24) {
        state_.projectiles.erase(state_.projectiles.begin());
    }
    state_.projectiles.push_back(p);
}

bool GameplayActions::check_target_hits(Vec3 center, float radius) noexcept {
    bool hit_any = false;
    const float r2 = radius * radius;
    for (auto& t : state_.targets) {
        if (!t.active) continue;
        const float dx = t.position.x - center.x;
        const float dy = t.position.y - center.y;
        const float dz = t.position.z - center.z;
        if (dx * dx + dy * dy + dz * dz <= r2) {
            t.active = false;
            t.hit_flash_timer = 0.75f;
            state_.score += 100;
            hit_any = true;
        }
    }
    return hit_any;
}

ActionsStepResult GameplayActions::step(
    const GamepadProcessedState& input,
    const CharacterState& ch,
    bool jumped_this_frame,
    float dt_sec) noexcept {
    ActionsStepResult res{};
    const float dt = std::clamp(dt_sec, 0.0f, 0.05f);

    // Back / View button: toggle interactive tactical map anytime
    if (input.just_pressed(GamepadButton::Back)) {
        state_.map_open = !state_.map_open;
        state_.last_action = state_.map_open ? "MAP OPEN" : "MAP CLOSED";
        res.requested_rumble = RumblePreset::LightTap;
    }

    // Start / Menu button: short tap toggles Pause; hold > 0.7s resets arena & spawn
    if (input.just_pressed(GamepadButton::Start)) {
        state_.paused = !state_.paused;
        state_.last_action = state_.paused ? "PAUSED" : "RESUMED";
        res.requested_rumble = RumblePreset::LightTap;
        state_.start_hold_timer = 0.0f;
    }
    if (input.is_held(GamepadButton::Start)) {
        state_.start_hold_timer += dt;
        if (state_.start_hold_timer >= 0.70f) {
            state_.start_hold_timer = -10.0f;  // Fire once per hold
            state_.paused = false;
            respawn_targets();
            state_.projectiles.clear();
            state_.last_action = "RESET SPAWN";
            res.request_reset_spawn = true;
            res.requested_rumble = RumblePreset::DashBurst;
        }
    } else {
        state_.start_hold_timer = 0.0f;
    }

    if (state_.paused) {
        if (input.just_pressed(GamepadButton::WestX)) {
            state_.paused = false;
            respawn_targets();
            state_.projectiles.clear();
            state_.last_action = "RESET SPAWN";
            res.request_reset_spawn = true;
            res.requested_rumble = RumblePreset::LightTap;
        }
        return res;
    }

    // Timers decay
    state_.melee_timer = std::max(0.0f, state_.melee_timer - dt);
    state_.melee_cooldown = std::max(0.0f, state_.melee_cooldown - dt);
    state_.fire_cooldown = std::max(0.0f, state_.fire_cooldown - dt);
    state_.emote_timer = std::max(0.0f, state_.emote_timer - dt);
    state_.jump_ring_timer = std::max(0.0f, state_.jump_ring_timer - dt);
    if (jumped_this_frame) {
        state_.jump_ring_timer = 0.35f;
        state_.last_action = "JUMP";
    }
    if (state_.scan_timer > 0.0f) {
        state_.scan_timer = std::max(0.0f, state_.scan_timer - dt);
        state_.scan_radius += 14.0f * dt;
    }
    for (auto& t : state_.targets) {
        t.hit_flash_timer = std::max(0.0f, t.hit_flash_timer - dt);
    }

    // D-Pad Left / Right: cycle Element Energy Mode
    if (input.just_pressed(GamepadButton::DpadRight)) {
        state_.element = static_cast<ElementMode>((static_cast<uint8_t>(state_.element) + 1) % 4);
        state_.last_action = element_name(state_.element);
        res.requested_rumble = RumblePreset::LightTap;
    } else if (input.just_pressed(GamepadButton::DpadLeft)) {
        state_.element = static_cast<ElementMode>((static_cast<uint8_t>(state_.element) + 3) % 4);
        state_.last_action = element_name(state_.element);
        res.requested_rumble = RumblePreset::LightTap;
    }

    // D-Pad Up: cycle Camera Preset
    if (input.just_pressed(GamepadButton::DpadUp)) {
        state_.camera_preset = static_cast<CameraPreset>((static_cast<uint8_t>(state_.camera_preset) + 1) % 3);
        state_.last_action = camera_preset_name(state_.camera_preset);
        res.requested_rumble = RumblePreset::LightTap;
    }

    // D-Pad Down: Celebrate Emote + Respawn all arena targets
    if (input.just_pressed(GamepadButton::DpadDown)) {
        state_.emote_timer = 1.2f;
        respawn_targets();
        state_.last_action = "EMOTE+TARGETS";
        res.requested_rumble = RumblePreset::PadZonePulse;
    }

    // R3 (RightThumb): recenter camera behind character
    if (input.just_pressed(GamepadButton::RightThumb)) {
        res.request_recenter_camera = true;
        state_.last_action = "CAM CENTER";
        res.requested_rumble = RumblePreset::LightTap;
    }

    // LB: Hold tactical Energy Shield
    const bool prev_shield = state_.shield_active;
    state_.shield_active = input.is_held(GamepadButton::LeftShoulder);
    if (state_.shield_active && !prev_shield) {
        state_.last_action = "SHIELD ON";
        res.requested_rumble = RumblePreset::LightTap;
    }

    // LT: Hold ADS Aim Zoom
    state_.aiming_ads = (input.left_trigger > 0.25f);

    // X: Melee Spin-Shockwave
    if (input.just_pressed(GamepadButton::WestX) && state_.melee_cooldown <= 0.0f) {
        state_.melee_timer = 0.34f;
        state_.melee_cooldown = 0.42f;
        state_.last_action = "MELEE SLASH";
        const bool hit = check_target_hits({ch.position.x, ch.position.y + 1.0f, ch.position.z}, 3.6f);
        res.requested_rumble = hit ? RumblePreset::HeavyLanding : RumblePreset::DashBurst;
    }

    // Y: Tactical Scan Pulse
    if (input.just_pressed(GamepadButton::NorthY)) {
        state_.scan_timer = 1.8f;
        state_.scan_radius = 0.5f;
        state_.last_action = "SCAN PULSE";
        res.requested_rumble = RumblePreset::HeavyLanding;
    }

    // RB: Fire 3D Energy Projectile
    if (input.just_pressed(GamepadButton::RightShoulder) && state_.fire_cooldown <= 0.0f) {
        spawn_projectile(ch);
        state_.fire_cooldown = 0.16f;
        state_.last_action = "FIRE SHOT";
        res.requested_rumble = RumblePreset::LightTap;
    }

    // Step projectiles + check target & arena hits
    for (auto it = state_.projectiles.begin(); it != state_.projectiles.end();) {
        it->ttl_sec -= dt;
        it->position.x += it->velocity.x * dt;
        it->position.y += it->velocity.y * dt;
        it->position.z += it->velocity.z * dt;
        const bool hit_target = check_target_hits(it->position, 1.15f);
        const bool out_bounds =
            std::abs(it->position.x) > ArenaLayout::kHalfExtent ||
            std::abs(it->position.z) > ArenaLayout::kHalfExtent ||
            it->position.y < 0.05f;
        if (hit_target) {
            state_.last_action = "TARGET HIT!";
            res.requested_rumble = RumblePreset::HeavyLanding;
            it = state_.projectiles.erase(it);
        } else if (it->ttl_sec <= 0.0f || out_bounds) {
            it = state_.projectiles.erase(it);
        } else {
            ++it;
        }
    }

    return res;
}

}  // namespace aaa_input
