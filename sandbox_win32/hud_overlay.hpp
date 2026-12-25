#pragma once

#include "core/character_locomotion.hpp"
#include "core/gamepad_types.hpp"
#include "core/gameplay_actions.hpp"

namespace aaa_sandbox {

// Renders 2D orthographic overlays directly in OpenGL:
// - Interactive Tactical Map (Back/View button)
// - Live Xbox Controller visualizer (shows all pressed buttons & analog sticks)
// - Pause indicator (Start button), Dash bar, Element color & Target score pips
class HudOverlay {
public:
    void render(
        int width,
        int height,
        const aaa_input::GamepadProcessedState& input,
        const aaa_input::CharacterState& ch,
        const aaa_input::GameplayActionsState& actions) const noexcept;

private:
    static void draw_rect(float x, float y, float w, float h, float r, float g, float b, float a) noexcept;
    static void draw_rect_outline(float x, float y, float w, float h, float r, float g, float b, float a) noexcept;
    static void draw_circle(float cx, float cy, float radius, float r, float g, float b, float a, bool filled) noexcept;
    static void draw_tactical_map(int width, int height, const aaa_input::CharacterState& ch, const aaa_input::GameplayActionsState& actions) noexcept;
    static void draw_gamepad_widget(int width, int height, const aaa_input::GamepadProcessedState& input, const aaa_input::GameplayActionsState& actions) noexcept;
    static void draw_pause_banner(int width, int height) noexcept;
};

}  // namespace aaa_sandbox
