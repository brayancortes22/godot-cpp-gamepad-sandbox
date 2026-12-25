#pragma once

#include "core/character_locomotion.hpp"
#include "glb_mesh_loader.hpp"

namespace aaa_sandbox {

class SandboxRenderer {
public:
    void init_gl() const noexcept;
    void render_frame(
        int width,
        int height,
        const GlbModel& arena_model,
        const GlbModel& humanoid_model,
        const aaa_input::CharacterState& character,
        const aaa_input::LocomotionConfig& cfg) const noexcept;

private:
    static void set_perspective(float fov_deg, float aspect, float z_near, float z_far) noexcept;
    static void set_look_at(
        float eye_x, float eye_y, float eye_z,
        float target_x, float target_y, float target_z) noexcept;
    static void draw_glb_model(const GlbModel& model) noexcept;
    static void draw_reference_grid() noexcept;
};

}  // namespace aaa_sandbox
