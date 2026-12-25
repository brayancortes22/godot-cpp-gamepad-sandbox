#include "sandbox_renderer.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <GL/gl.h>

#include <cmath>

namespace aaa_sandbox {

namespace {

constexpr float kPi = 3.14159265359f;
constexpr float kTwoPi = 6.28318530718f;

}  // namespace

void SandboxRenderer::init_gl() const noexcept {
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);

    const GLfloat ambient[] = {0.32f, 0.36f, 0.44f, 1.0f};
    const GLfloat diffuse[] = {0.95f, 0.93f, 0.88f, 1.0f};
    const GLfloat specular[] = {0.25f, 0.25f, 0.25f, 1.0f};
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);
    glClearColor(0.07f, 0.09f, 0.13f, 1.0f);
}

void SandboxRenderer::set_perspective(float fov_deg, float aspect, float z_near, float z_far) noexcept {
    const float f = 1.0f / std::tan(fov_deg * 0.5f * kPi / 180.0f);
    const float m[16] = {
        f / aspect, 0.0f, 0.0f, 0.0f,
        0.0f, f, 0.0f, 0.0f,
        0.0f, 0.0f, (z_far + z_near) / (z_near - z_far), -1.0f,
        0.0f, 0.0f, (2.0f * z_far * z_near) / (z_near - z_far), 0.0f,
    };
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(m);
}

void SandboxRenderer::set_look_at(
    float eye_x, float eye_y, float eye_z,
    float target_x, float target_y, float target_z) noexcept {
    float fx = target_x - eye_x;
    float fy = target_y - eye_y;
    float fz = target_z - eye_z;
    const float flen = std::sqrt(fx * fx + fy * fy + fz * fz);
    if (flen > 1e-5f) {
        fx /= flen; fy /= flen; fz /= flen;
    }
    float sx = -fz;
    float sz = fx;
    const float slen = std::sqrt(sx * sx + sz * sz);
    if (slen > 1e-5f) {
        sx /= slen; sz /= slen;
    }
    const float ux = -sz * fy;
    const float uy = sz * fx - sx * fz;
    const float uz = sx * fy;
    const float m[16] = {
        sx, ux, -fx, 0.0f,
        0.0f, uy, -fy, 0.0f,
        sz, uz, -fz, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
    };
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(m);
    glTranslatef(-eye_x, -eye_y, -eye_z);
}

void SandboxRenderer::draw_glb_model(const GlbModel& model) noexcept {
    for (const auto& prim : model.primitives) {
        glColor4f(prim.base_color[0], prim.base_color[1], prim.base_color[2], prim.base_color[3]);
        const bool has_normals = (prim.normals.size() == prim.positions.size());
        glBegin(GL_TRIANGLES);
        if (!prim.indices.empty()) {
            for (uint32_t idx : prim.indices) {
                const size_t base = static_cast<size_t>(idx) * 3;
                if (base + 2 >= prim.positions.size()) continue;
                if (has_normals) glNormal3f(prim.normals[base], prim.normals[base + 1], prim.normals[base + 2]);
                glVertex3f(prim.positions[base], prim.positions[base + 1], prim.positions[base + 2]);
            }
        } else {
            for (size_t base = 0; base + 2 < prim.positions.size(); base += 3) {
                if (has_normals) glNormal3f(prim.normals[base], prim.normals[base + 1], prim.normals[base + 2]);
                glVertex3f(prim.positions[base], prim.positions[base + 1], prim.positions[base + 2]);
            }
        }
        glEnd();
    }
}

void SandboxRenderer::draw_reference_grid() noexcept {
    glDisable(GL_LIGHTING);
    glColor3f(0.22f, 0.27f, 0.35f);
    glBegin(GL_LINES);
    for (int i = -20; i <= 20; i += 2) {
        const float f = static_cast<float>(i);
        glVertex3f(f, 0.01f, -20.0f); glVertex3f(f, 0.01f, 20.0f);
        glVertex3f(-20.0f, 0.01f, f); glVertex3f(20.0f, 0.01f, f);
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

void SandboxRenderer::draw_ring_3d(float x, float y, float z, float radius, float r, float g, float b, float a) noexcept {
    glColor4f(r, g, b, a);
    glLineWidth(2.5f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 36; ++i) {
        const float ang = kTwoPi * static_cast<float>(i) / 36.0f;
        glVertex3f(x + std::cos(ang) * radius, y, z + std::sin(ang) * radius);
    }
    glEnd();
    glLineWidth(1.0f);
}

void SandboxRenderer::draw_wire_octahedron(float x, float y, float z, float rad, float r, float g, float b, float a) noexcept {
    glPushMatrix();
    glTranslatef(x, y, z);
    glColor4f(r, g, b, a);
    const float v[6][3] = {
        {0, rad, 0}, {0, -rad, 0}, {rad, 0, 0}, {-rad, 0, 0}, {0, 0, rad}, {0, 0, -rad}
    };
    const int e[12][2] = {
        {0, 2}, {0, 3}, {0, 4}, {0, 5}, {1, 2}, {1, 3}, {1, 4}, {1, 5}, {2, 4}, {4, 3}, {3, 5}, {5, 2}
    };
    glBegin(GL_LINES);
    for (const auto& seg : e) {
        glVertex3fv(v[seg[0]]);
        glVertex3fv(v[seg[1]]);
    }
    glEnd();
    glPopMatrix();
}

void SandboxRenderer::draw_action_vfx(const aaa_input::CharacterState& ch, const aaa_input::GameplayActionsState& act) noexcept {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const auto rgb = aaa_input::GameplayActions::element_rgb(act.element);

    // Interactive Arena Targets (3D glowing beacons)
    for (const auto& t : act.targets) {
        if (t.active) {
            const float hover = std::sin(ch.anim_phase * 0.9f) * 0.14f;
            draw_wire_octahedron(t.position.x, t.position.y + hover, t.position.z, 0.58f, 1.0f, 0.30f, 0.24f, 0.95f);
            draw_ring_3d(t.position.x, t.position.y - 0.5f, t.position.z, 0.65f, 1.0f, 0.50f, 0.20f, 0.65f);
        } else if (t.hit_flash_timer > 0.0f) {
            draw_ring_3d(t.position.x, t.position.y, t.position.z, 0.8f + (0.75f - t.hit_flash_timer) * 2.5f,
                         0.20f, 0.98f, 0.45f, t.hit_flash_timer);
        }
    }

    // Energy Projectiles (RB)
    for (const auto& p : act.projectiles) {
        const auto prgb = aaa_input::GameplayActions::element_rgb(p.element);
        draw_wire_octahedron(p.position.x, p.position.y, p.position.z, 0.24f, prgb[0], prgb[1], prgb[2], 1.0f);
    }

    // Energy Shield (LB)
    if (act.shield_active) {
        draw_wire_octahedron(ch.position.x, ch.position.y + 1.0f, ch.position.z, 1.25f, rgb[0], rgb[1], rgb[2], 0.92f);
        draw_ring_3d(ch.position.x, ch.position.y + 0.95f, ch.position.z, 1.22f, rgb[0], rgb[1], rgb[2], 0.85f);
    }

    // Melee Shockwave Ring (X)
    if (act.melee_timer > 0.0f) {
        const float prog = 1.0f - (act.melee_timer / 0.34f);
        draw_ring_3d(ch.position.x, ch.position.y + 0.95f, ch.position.z, 0.8f + prog * 3.0f, rgb[0], rgb[1], rgb[2], 1.0f - prog);
    }

    // Jump / Double Jump Ring (A)
    if (act.jump_ring_timer > 0.0f) {
        const float prog = 1.0f - (act.jump_ring_timer / 0.35f);
        draw_ring_3d(ch.position.x, ch.position.y + 0.08f, ch.position.z, 0.45f + prog * 1.4f, 0.30f, 0.95f, 0.52f, 1.0f - prog);
    }

    // Tactical Scan Pulse (Y)
    if (act.scan_timer > 0.0f) {
        const float alpha = std::min(1.0f, act.scan_timer);
        draw_ring_3d(ch.position.x, ch.position.y + 0.20f, ch.position.z, act.scan_radius, 0.12f, 0.92f, 0.98f, alpha);
        draw_ring_3d(ch.position.x, ch.position.y + 1.20f, ch.position.z, act.scan_radius * 0.85f, 0.12f, 0.92f, 0.98f, alpha * 0.65f);
    }

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void SandboxRenderer::render_frame(
    int width,
    int height,
    const GlbModel& arena_model,
    const GlbModel& humanoid_model,
    const aaa_input::CharacterState& ch,
    const aaa_input::LocomotionConfig& cfg,
    const aaa_input::GameplayActionsState& actions) const noexcept {
    if (width <= 0 || height <= 0) return;

    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const float fov = actions.aiming_ads ? 42.0f : 58.0f;
    set_perspective(fov, static_cast<float>(width) / static_cast<float>(height), 0.1f, 140.0f);

    float dist = cfg.camera_distance;
    float pitch_bias = 0.0f;
    if (actions.camera_preset == aaa_input::CameraPreset::CloseShoulder) dist = 3.2f;
    else if (actions.camera_preset == aaa_input::CameraPreset::TacticalHigh) { dist = 10.5f; pitch_bias = 0.42f; }
    if (actions.aiming_ads) dist *= 0.65f;

    const float pitch = std::min(1.30f, ch.camera_pitch_rad + pitch_bias);
    const float target_x = ch.position.x;
    const float target_y = ch.position.y + 1.35f;
    const float target_z = ch.position.z;

    const float cos_p = std::cos(pitch);
    const float eye_x = target_x + std::sin(ch.camera_yaw_rad) * cos_p * dist;
    const float eye_y = target_y + std::sin(pitch) * dist;
    const float eye_z = target_z + std::cos(ch.camera_yaw_rad) * cos_p * dist;

    set_look_at(eye_x, eye_y, eye_z, target_x, target_y, target_z);

    const GLfloat light_pos[] = {12.0f, 24.0f, 14.0f, 0.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, light_pos);

    draw_glb_model(arena_model);
    draw_reference_grid();

    // Render Blender humanoid with locomotion, melee spin (X), and emote (D-Pad Down) cues
    glPushMatrix();
    const bool moving = (ch.anim_state == aaa_input::LocomotionAnimState::Walk ||
                         ch.anim_state == aaa_input::LocomotionAnimState::Run);
    float bob_y = moving ? std::abs(std::sin(ch.anim_phase)) * 0.07f : 0.0f;
    if (actions.emote_timer > 0.0f) {
        bob_y += std::abs(std::sin(actions.emote_timer * 14.0f)) * 0.22f;
    }
    const float lean_deg = (ch.anim_state == aaa_input::LocomotionAnimState::Dash) ? 18.0f
                         : (ch.anim_state == aaa_input::LocomotionAnimState::Run)  ? 10.0f
                         : (ch.anim_state == aaa_input::LocomotionAnimState::Walk) ? 4.0f : 0.0f;
    const float spin_deg = (actions.melee_timer > 0.0f) ? (actions.melee_timer / 0.34f) * 360.0f
                         : (actions.emote_timer > 0.0f) ? (actions.emote_timer * 300.0f) : 0.0f;

    glTranslatef(ch.position.x, ch.position.y + bob_y, ch.position.z);
    glRotatef(ch.facing_yaw_rad * (180.0f / kPi) + spin_deg, 0.0f, 1.0f, 0.0f);
    glRotatef(lean_deg, 1.0f, 0.0f, 0.0f);
    draw_glb_model(humanoid_model);
    glPopMatrix();

    draw_action_vfx(ch, actions);
}

}  // namespace aaa_sandbox
