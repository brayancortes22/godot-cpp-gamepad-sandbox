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
        fx /= flen;
        fy /= flen;
        fz /= flen;
    }

    // Side = forward x up(0,1,0)
    float sx = -fz;
    float sy = 0.0f;
    float sz = fx;
    const float slen = std::sqrt(sx * sx + sz * sz);
    if (slen > 1e-5f) {
        sx /= slen;
        sz /= slen;
    }

    // Recomputed up = side x forward
    const float ux = sy * fz - sz * fy;
    const float uy = sz * fx - sx * fz;
    const float uz = sx * fy - sy * fx;

    const float m[16] = {
        sx, ux, -fx, 0.0f,
        sy, uy, -fy, 0.0f,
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
                if (has_normals) {
                    glNormal3f(prim.normals[base], prim.normals[base + 1], prim.normals[base + 2]);
                }
                glVertex3f(prim.positions[base], prim.positions[base + 1], prim.positions[base + 2]);
            }
        } else {
            for (size_t base = 0; base + 2 < prim.positions.size(); base += 3) {
                if (has_normals) {
                    glNormal3f(prim.normals[base], prim.normals[base + 1], prim.normals[base + 2]);
                }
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
        glVertex3f(f, 0.01f, -20.0f);
        glVertex3f(f, 0.01f, 20.0f);
        glVertex3f(-20.0f, 0.01f, f);
        glVertex3f(20.0f, 0.01f, f);
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

void SandboxRenderer::render_frame(
    int width,
    int height,
    const GlbModel& arena_model,
    const GlbModel& humanoid_model,
    const aaa_input::CharacterState& ch,
    const aaa_input::LocomotionConfig& cfg) const noexcept {
    if (width <= 0 || height <= 0) return;

    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    set_perspective(58.0f, static_cast<float>(width) / static_cast<float>(height), 0.1f, 120.0f);

    const float target_x = ch.position.x;
    const float target_y = ch.position.y + 1.35f;
    const float target_z = ch.position.z;

    const float cos_p = std::cos(ch.camera_pitch_rad);
    const float eye_x = target_x + std::sin(ch.camera_yaw_rad) * cos_p * cfg.camera_distance;
    const float eye_y = target_y + std::sin(ch.camera_pitch_rad) * cfg.camera_distance;
    const float eye_z = target_z + std::cos(ch.camera_yaw_rad) * cos_p * cfg.camera_distance;

    set_look_at(eye_x, eye_y, eye_z, target_x, target_y, target_z);

    const GLfloat light_pos[] = {12.0f, 24.0f, 14.0f, 0.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, light_pos);

    draw_glb_model(arena_model);
    draw_reference_grid();

    // Render Blender humanoid with locomotion pose cues (bobbing + forward lean)
    glPushMatrix();
    const bool moving = (ch.anim_state == aaa_input::LocomotionAnimState::Walk ||
                         ch.anim_state == aaa_input::LocomotionAnimState::Run);
    const float bob_y = moving ? std::abs(std::sin(ch.anim_phase)) * 0.07f : 0.0f;
    const float lean_deg = (ch.anim_state == aaa_input::LocomotionAnimState::Dash) ? 18.0f
                         : (ch.anim_state == aaa_input::LocomotionAnimState::Run)  ? 10.0f
                         : (ch.anim_state == aaa_input::LocomotionAnimState::Walk) ? 4.0f : 0.0f;

    glTranslatef(ch.position.x, ch.position.y + bob_y, ch.position.z);
    glRotatef(ch.facing_yaw_rad * (180.0f / kPi), 0.0f, 1.0f, 0.0f);
    glRotatef(lean_deg, 1.0f, 0.0f, 0.0f);
    draw_glb_model(humanoid_model);
    glPopMatrix();
}

}  // namespace aaa_sandbox
