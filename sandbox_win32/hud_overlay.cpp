#include "hud_overlay.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <GL/gl.h>

#include <cmath>

#include "core/arena_layout.hpp"

namespace aaa_sandbox {

namespace {

constexpr float kTwoPi = 6.28318530718f;

}  // namespace

void HudOverlay::draw_rect(float x, float y, float w, float h, float r, float g, float b, float a) noexcept {
    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void HudOverlay::draw_rect_outline(float x, float y, float w, float h, float r, float g, float b, float a) noexcept {
    glColor4f(r, g, b, a);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void HudOverlay::draw_circle(float cx, float cy, float radius, float r, float g, float b, float a, bool filled) noexcept {
    glColor4f(r, g, b, a);
    glBegin(filled ? GL_TRIANGLE_FAN : GL_LINE_LOOP);
    if (filled) glVertex2f(cx, cy);
    for (int i = 0; i <= 24; ++i) {
        const float ang = kTwoPi * static_cast<float>(i) / 24.0f;
        glVertex2f(cx + std::cos(ang) * radius, cy + std::sin(ang) * radius);
    }
    glEnd();
}

void HudOverlay::draw_tactical_map(
    int width,
    int height,
    const aaa_input::CharacterState& ch,
    const aaa_input::GameplayActionsState& actions) noexcept {
    const float map_size = std::min(static_cast<float>(width), static_cast<float>(height)) * 0.56f;
    const float ox = (static_cast<float>(width) - map_size) * 0.5f;
    const float oy = (static_cast<float>(height) - map_size) * 0.5f;
    const auto to_x = [&](float wx) { return ox + ((wx + 20.0f) / 40.0f) * map_size; };
    const auto to_y = [&](float wz) { return oy + ((wz + 20.0f) / 40.0f) * map_size; };

    draw_rect(ox - 12.0f, oy - 12.0f, map_size + 24.0f, map_size + 24.0f, 0.04f, 0.06f, 0.10f, 0.88f);
    draw_rect_outline(ox, oy, map_size, map_size, 0.14f, 0.85f, 0.95f, 0.95f);

    // Ramp
    const auto& rp = aaa_input::ArenaLayout::kRamp;
    draw_rect(to_x(rp.min_x), to_y(rp.z_end), to_x(rp.max_x) - to_x(rp.min_x), to_y(rp.z_start) - to_y(rp.z_end),
              0.30f, 0.42f, 0.56f, 0.85f);

    // Boxes & Cover
    for (const auto& b : aaa_input::ArenaLayout::kSolidBoxes) {
        const float cr = b.is_cover ? 0.82f : 0.34f;
        const float cg = b.is_cover ? 0.44f : 0.40f;
        const float cb = b.is_cover ? 0.16f : 0.52f;
        draw_rect(to_x(b.min_x), to_y(b.min_z), to_x(b.max_x) - to_x(b.min_x), to_y(b.max_z) - to_y(b.min_z),
                  cr, cg, cb, 0.90f);
    }

    // Rumble Pad
    const auto& pad = aaa_input::ArenaLayout::kRumblePad;
    draw_rect(to_x(pad.min_x), to_y(pad.min_z), to_x(pad.max_x) - to_x(pad.min_x), to_y(pad.max_z) - to_y(pad.min_z),
              0.10f, 0.85f, 0.95f, 0.80f);

    // Targets
    for (const auto& t : actions.targets) {
        draw_circle(to_x(t.position.x), to_y(t.position.z), 6.0f,
                    t.active ? 1.0f : 0.25f, t.active ? 0.28f : 0.90f, t.active ? 0.25f : 0.45f, 0.95f, true);
    }

    // Projectiles
    const auto rgb = aaa_input::GameplayActions::element_rgb(actions.element);
    for (const auto& p : actions.projectiles) {
        draw_circle(to_x(p.position.x), to_y(p.position.z), 4.0f, rgb[0], rgb[1], rgb[2], 1.0f, true);
    }

    // Player arrow
    const float px = to_x(ch.position.x);
    const float py = to_y(ch.position.z);
    const float fx = std::sin(ch.facing_yaw_rad);
    const float fz = std::cos(ch.facing_yaw_rad);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glBegin(GL_TRIANGLES);
    glVertex2f(px + fx * 11.0f, py + fz * 11.0f);
    glVertex2f(px - fz * 6.0f - fx * 6.0f, py + fx * 6.0f - fz * 6.0f);
    glVertex2f(px + fz * 6.0f - fx * 6.0f, py - fx * 6.0f - fz * 6.0f);
    glEnd();
}

void HudOverlay::draw_gamepad_widget(
    int /*width*/,
    int height,
    const aaa_input::GamepadProcessedState& in,
    const aaa_input::GameplayActionsState& actions) noexcept {
    using aaa_input::GamepadButton;
    const float bx = 20.0f;
    const float by = static_cast<float>(height) - 146.0f;
    draw_rect(bx, by, 268.0f, 126.0f, 0.05f, 0.07f, 0.11f, 0.78f);
    draw_rect_outline(bx, by, 268.0f, 126.0f, 0.22f, 0.28f, 0.38f, 0.85f);

    // LB / RB + LT / RT bars
    const auto bump = [&](float x, bool held, float tr) {
        draw_rect(x, by + 8.0f, 48.0f, 11.0f, held ? 0.18f : 0.20f, held ? 0.90f : 0.24f, held ? 0.98f : 0.30f, 0.95f);
        draw_rect(x + 54.0f, by + 8.0f, 34.0f, 11.0f, 0.16f, 0.18f, 0.22f, 0.9f);
        draw_rect(x + 54.0f, by + 8.0f, 34.0f * tr, 11.0f, 0.96f, 0.56f, 0.14f, 0.95f);
    };
    bump(bx + 14.0f, in.is_held(GamepadButton::LeftShoulder), in.left_trigger);
    bump(bx + 164.0f, in.is_held(GamepadButton::RightShoulder), in.right_trigger);

    // Left & Right Stick indicators
    draw_circle(bx + 44.0f, by + 56.0f, 18.0f, 0.35f, 0.42f, 0.52f, 0.9f, false);
    draw_circle(bx + 44.0f + in.move_axis.x * 13.0f, by + 56.0f - in.move_axis.y * 13.0f, 5.5f,
                in.is_held(GamepadButton::LeftThumb) ? 0.98f : 0.20f, 0.90f, 0.98f, 1.0f, true);

    draw_circle(bx + 168.0f, by + 90.0f, 16.0f, 0.35f, 0.42f, 0.52f, 0.9f, false);
    draw_circle(bx + 168.0f + in.look_axis.x * 11.0f, by + 90.0f - in.look_axis.y * 11.0f, 5.0f,
                in.is_held(GamepadButton::RightThumb) ? 0.98f : 0.95f, 0.65f, 0.20f, 1.0f, true);

    // D-Pad (Up/Down/Left/Right)
    const auto dbtn = [&](float x, float y, GamepadButton b) {
        const bool h = in.is_held(b);
        draw_rect(x, y, 13.0f, 13.0f, h ? 0.95f : 0.24f, h ? 0.85f : 0.28f, h ? 0.25f : 0.36f, 0.95f);
    };
    dbtn(bx + 92.0f, by + 72.0f, GamepadButton::DpadUp);
    dbtn(bx + 92.0f, by + 100.0f, GamepadButton::DpadDown);
    dbtn(bx + 78.0f, by + 86.0f, GamepadButton::DpadLeft);
    dbtn(bx + 106.0f, by + 86.0f, GamepadButton::DpadRight);

    // Back (Map) & Start (Pause)
    draw_circle(bx + 116.0f, by + 52.0f, 6.0f, actions.map_open ? 0.14f : 0.32f,
                actions.map_open ? 0.92f : 0.36f, actions.map_open ? 0.98f : 0.44f, 0.95f, true);
    draw_circle(bx + 148.0f, by + 52.0f, 6.0f, actions.paused ? 0.98f : 0.32f,
                actions.paused ? 0.36f : 0.36f, actions.paused ? 0.22f : 0.44f, 0.95f, true);

    // Face buttons A (Green), B (Red), X (Blue), Y (Yellow)
    const auto fbtn = [&](float cx, float cy, GamepadButton b, float r, float g, float bl) {
        const float k = in.is_held(b) ? 1.0f : 0.32f;
        draw_circle(cx, cy, 8.5f, r * k, g * k, bl * k, 0.98f, true);
    };
    fbtn(bx + 224.0f, by + 76.0f, GamepadButton::SouthA, 0.20f, 0.92f, 0.36f);
    fbtn(bx + 242.0f, by + 58.0f, GamepadButton::EastB, 0.96f, 0.26f, 0.24f);
    fbtn(bx + 206.0f, by + 58.0f, GamepadButton::WestX, 0.22f, 0.62f, 0.98f);
    fbtn(bx + 224.0f, by + 40.0f, GamepadButton::NorthY, 0.98f, 0.84f, 0.18f);

    // Active Element Swatch + Target Score Pips (top-left of screen)
    const auto rgb = aaa_input::GameplayActions::element_rgb(actions.element);
    draw_rect(20.0f, 20.0f, 152.0f, 34.0f, 0.05f, 0.07f, 0.11f, 0.78f);
    draw_rect(28.0f, 28.0f, 18.0f, 18.0f, rgb[0], rgb[1], rgb[2], 1.0f);
    for (size_t i = 0; i < actions.targets.size(); ++i) {
        const bool cleared = !actions.targets[i].active;
        draw_circle(64.0f + static_cast<float>(i) * 26.0f, 37.0f, 7.0f,
                    cleared ? 0.22f : 0.95f, cleared ? 0.95f : 0.32f, cleared ? 0.48f : 0.26f, 0.95f, true);
    }
}

void HudOverlay::draw_pause_banner(int width, int height) noexcept {
    const float cx = static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(height) * 0.5f;
    draw_rect(cx - 88.0f, cy - 52.0f, 176.0f, 104.0f, 0.04f, 0.06f, 0.10f, 0.86f);
    draw_rect_outline(cx - 88.0f, cy - 52.0f, 176.0f, 104.0f, 0.98f, 0.52f, 0.18f, 0.95f);
    // Classic Pause || bars
    draw_rect(cx - 26.0f, cy - 28.0f, 18.0f, 56.0f, 0.98f, 0.98f, 0.98f, 0.95f);
    draw_rect(cx + 8.0f, cy - 28.0f, 18.0f, 56.0f, 0.98f, 0.98f, 0.98f, 0.95f);
}

void HudOverlay::render(
    int width,
    int height,
    const aaa_input::GamepadProcessedState& input,
    const aaa_input::CharacterState& ch,
    const aaa_input::GameplayActionsState& actions) const noexcept {
    if (width <= 0 || height <= 0) return;

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0.0, static_cast<double>(width), static_cast<double>(height), 0.0, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    if (actions.map_open) {
        draw_tactical_map(width, height, ch, actions);
    }
    if (actions.paused) {
        draw_pause_banner(width, height);
    }
    draw_gamepad_widget(width, height, input, actions);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
}

}  // namespace aaa_sandbox
