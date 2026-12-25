#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "character_locomotion.hpp"
#include "gamepad_types.hpp"

namespace aaa_input {

enum class ElementMode : uint8_t {
    PlasmaCyan = 0,
    SolarOrange = 1,
    BioGreen = 2,
    VoidViolet = 3,
};

enum class CameraPreset : uint8_t {
    Standard = 0,
    CloseShoulder = 1,
    TacticalHigh = 2,
};

struct Projectile {
    Vec3 position{};
    Vec3 velocity{};
    float ttl_sec = 0.0f;
    ElementMode element = ElementMode::PlasmaCyan;
};

struct ArenaTarget {
    Vec3 position{};
    bool active = true;
    float hit_flash_timer = 0.0f;
};

struct GameplayActionsState {
    bool paused = false;
    bool map_open = false;
    bool shield_active = false;
    bool aiming_ads = false;
    ElementMode element = ElementMode::PlasmaCyan;
    CameraPreset camera_preset = CameraPreset::Standard;

    float melee_timer = 0.0f;
    float melee_cooldown = 0.0f;
    float scan_timer = 0.0f;
    float scan_radius = 0.0f;
    float fire_cooldown = 0.0f;
    float emote_timer = 0.0f;
    float jump_ring_timer = 0.0f;
    float start_hold_timer = 0.0f;
    uint32_t score = 0;
    const char* last_action = "READY";

    std::vector<Projectile> projectiles;
    std::array<ArenaTarget, 4> targets{};
};

struct ActionsStepResult {
    RumblePreset requested_rumble = RumblePreset::None;
    bool request_reset_spawn = false;
    bool request_recenter_camera = false;
};

class GameplayActions {
public:
    GameplayActions() noexcept;

    void reset_all() noexcept;
    void respawn_targets() noexcept;

    [[nodiscard]] ActionsStepResult step(
        const GamepadProcessedState& input,
        const CharacterState& character,
        bool jumped_this_frame,
        float dt_sec) noexcept;

    [[nodiscard]] const GameplayActionsState& state() const noexcept { return state_; }
    [[nodiscard]] static std::array<float, 3> element_rgb(ElementMode mode) noexcept;
    [[nodiscard]] static const char* element_name(ElementMode mode) noexcept;
    [[nodiscard]] static const char* camera_preset_name(CameraPreset preset) noexcept;

private:
    void spawn_projectile(const CharacterState& character) noexcept;
    bool check_target_hits(Vec3 center, float radius) noexcept;

    GameplayActionsState state_{};
};

}  // namespace aaa_input
