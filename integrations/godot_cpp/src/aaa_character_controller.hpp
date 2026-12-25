#pragma once

#include <godot_cpp/classes/character_body3d.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/node_path.hpp>

#include "godot_gamepad_bridge.hpp"

namespace aaa_godot {

// Drop-in Godot 4 / Aurora Engine CharacterBody3D driven by core::GamepadNormalizer.
class AAACharacterController : public godot::CharacterBody3D {
    GDCLASS(AAACharacterController, godot::CharacterBody3D)

public:
    AAACharacterController() = default;

    void _ready() override;
    void _input(const godot::Ref<godot::InputEvent>& event) override;
    void _physics_process(double delta) override;

    void set_camera_pivot_path(const godot::NodePath& path) { camera_pivot_path_ = path; }
    [[nodiscard]] godot::NodePath get_camera_pivot_path() const { return camera_pivot_path_; }

    void set_walk_speed(float speed) { walk_speed_ = speed; }
    [[nodiscard]] float get_walk_speed() const { return walk_speed_; }

    void set_sprint_speed(float speed) { sprint_speed_ = speed; }
    [[nodiscard]] float get_sprint_speed() const { return sprint_speed_; }

    void set_jump_velocity(float vel) { jump_velocity_ = vel; }
    [[nodiscard]] float get_jump_velocity() const { return jump_velocity_; }

protected:
    static void _bind_methods();

private:
    GodotGamepadBridge gamepad_;
    godot::NodePath camera_pivot_path_;
    float walk_speed_ = 4.5f;
    float sprint_speed_ = 8.2f;
    float jump_velocity_ = 8.4f;
    float gravity_ = 22.0f;
    float camera_yaw_ = 0.0f;
    float camera_pitch_ = -0.30f;
    bool was_on_floor_ = true;
};

}  // namespace aaa_godot
