#include <cmath>
#include <cstdlib>
#include <iostream>

#include "core/arena_layout.hpp"
#include "core/character_locomotion.hpp"
#include "core/gamepad_normalizer.hpp"
#include "core/gameplay_actions.hpp"

using namespace aaa_input;

#define REQUIRE(cond)                                                                      \
    do {                                                                                   \
        if (!(cond)) {                                                                     \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << " -> " #cond << "\n"; \
            std::exit(1);                                                                  \
        }                                                                                  \
    } while (false)

namespace {

void test_scaled_radial_deadzone() {
    const Vec2 inside = GamepadNormalizer::apply_scaled_radial_deadzone({0.10f, -0.08f}, 0.16f, 0.95f, 1.5f);
    REQUIRE(inside.x == 0.0f && inside.y == 0.0f);

    const Vec2 full = GamepadNormalizer::apply_scaled_radial_deadzone({0.98f, 0.0f}, 0.16f, 0.95f, 2.0f);
    REQUIRE(std::abs(full.x - 1.0f) < 1e-4f && std::abs(full.y) < 1e-4f);

    const Vec2 edge = GamepadNormalizer::apply_scaled_radial_deadzone({0.17f, 0.0f}, 0.16f, 0.95f, 1.0f);
    REQUIRE(edge.x > 0.0f && edge.x < 0.05f);
}

void test_button_edges_and_device_switch() {
    GamepadNormalizer norm;
    GamepadRawState raw{};
    raw.connected = true;
    raw.buttons_mask = static_cast<uint16_t>(GamepadButton::SouthA);

    const auto f1 = norm.process(raw, false);
    REQUIRE(f1.just_pressed(GamepadButton::SouthA));
    REQUIRE(f1.active_mode == InputDeviceMode::Gamepad);

    raw.buttons_mask = 0;
    const auto f2 = norm.process(raw, true);
    REQUIRE(f2.just_released(GamepadButton::SouthA));
    REQUIRE(f2.active_mode == InputDeviceMode::KeyboardMouse);
}

void test_locomotion_double_jump_dash_and_ramp() {
    GamepadTuningConfig tuning{};
    GamepadNormalizer norm(tuning);
    CharacterLocomotion loco{};

    GamepadRawState raw{};
    raw.connected = true;
    raw.left_stick_y = 1.0f;
    for (int i = 0; i < 160; ++i) {
        (void)loco.step(norm.process(raw), tuning, 1.0f / 60.0f);
    }
    REQUIRE(loco.state().position.z < -4.0f);
    REQUIRE(loco.state().position.y > 0.4f);

    // First jump (A) + release + air double jump (A)
    raw.buttons_mask = static_cast<uint16_t>(GamepadButton::SouthA);
    REQUIRE(loco.step(norm.process(raw), tuning, 1.0f / 60.0f).jumped_this_frame);
    raw.buttons_mask = 0;
    (void)loco.step(norm.process(raw), tuning, 1.0f / 60.0f);
    raw.buttons_mask = static_cast<uint16_t>(GamepadButton::SouthA);
    REQUIRE(loco.step(norm.process(raw), tuning, 1.0f / 60.0f).jumped_this_frame);

    // Dash (B)
    raw.buttons_mask = static_cast<uint16_t>(GamepadButton::EastB);
    const auto dash_out = loco.step(norm.process(raw), tuning, 1.0f / 60.0f);
    REQUIRE(dash_out.dashed_this_frame);
    REQUIRE(dash_out.requested_rumble == RumblePreset::DashBurst);
}

void test_all_interactive_buttons() {
    GamepadNormalizer norm;
    CharacterLocomotion loco;
    GameplayActions actions;
    GamepadRawState raw{};
    raw.connected = true;

    // Back toggles tactical map
    raw.buttons_mask = static_cast<uint16_t>(GamepadButton::Back);
    (void)actions.step(norm.process(raw), loco.state(), false, 1.0f / 60.0f);
    REQUIRE(actions.state().map_open);

    // D-Pad Right cycles element & D-Pad Up cycles camera
    raw.buttons_mask = static_cast<uint16_t>(GamepadButton::DpadRight) |
                       static_cast<uint16_t>(GamepadButton::DpadUp);
    (void)actions.step(norm.process(raw), loco.state(), false, 1.0f / 60.0f);
    REQUIRE(actions.state().element == ElementMode::SolarOrange);
    REQUIRE(actions.state().camera_preset == CameraPreset::CloseShoulder);

    // LB activates shield, RB spawns projectile, X starts melee, Y starts scan
    raw.buttons_mask = static_cast<uint16_t>(GamepadButton::LeftShoulder) |
                       static_cast<uint16_t>(GamepadButton::RightShoulder) |
                       static_cast<uint16_t>(GamepadButton::WestX) |
                       static_cast<uint16_t>(GamepadButton::NorthY);
    (void)actions.step(norm.process(raw), loco.state(), false, 1.0f / 60.0f);
    REQUIRE(actions.state().shield_active);
    REQUIRE(!actions.state().projectiles.empty());
    REQUIRE(actions.state().melee_timer > 0.0f);
    REQUIRE(actions.state().scan_timer > 0.0f);

    // Start toggles pause
    raw.buttons_mask = static_cast<uint16_t>(GamepadButton::Start);
    (void)actions.step(norm.process(raw), loco.state(), false, 1.0f / 60.0f);
    REQUIRE(actions.state().paused);
}

void test_rumble_pad_detection() {
    REQUIRE(ArenaLayout::is_inside_rumble_pad({-5.0f, 0.0f, 3.0f}));
    REQUIRE(!ArenaLayout::is_inside_rumble_pad({0.0f, 0.0f, 0.0f}));
}

}  // namespace

int main() {
    test_scaled_radial_deadzone();
    test_button_edges_and_device_switch();
    test_locomotion_double_jump_dash_and_ramp();
    test_all_interactive_buttons();
    test_rumble_pad_detection();
    std::cout << "[PASS] All 5 core gamepad, locomotion & interactive action tests succeeded.\n";
    return 0;
}
