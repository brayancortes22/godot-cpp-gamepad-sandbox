#include "aaa_character_controller.hpp"

#include <algorithm>
#include <cmath>

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/core/class_db.hpp>

namespace aaa_godot {

void AAACharacterController::_bind_methods() {
    using godot::ClassDB;
    using godot::D_METHOD;
    using godot::PropertyInfo;
    using godot::Variant;

    ClassDB::bind_method(D_METHOD("set_camera_pivot_path", "path"), &AAACharacterController::set_camera_pivot_path);
    ClassDB::bind_method(D_METHOD("get_camera_pivot_path"), &AAACharacterController::get_camera_pivot_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "camera_pivot_path"), "set_camera_pivot_path", "get_camera_pivot_path");

    ClassDB::bind_method(D_METHOD("set_walk_speed", "speed"), &AAACharacterController::set_walk_speed);
    ClassDB::bind_method(D_METHOD("get_walk_speed"), &AAACharacterController::get_walk_speed);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "walk_speed"), "set_walk_speed", "get_walk_speed");

    ClassDB::bind_method(D_METHOD("set_sprint_speed", "speed"), &AAACharacterController::set_sprint_speed);
    ClassDB::bind_method(D_METHOD("get_sprint_speed"), &AAACharacterController::get_sprint_speed);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "sprint_speed"), "set_sprint_speed", "get_sprint_speed");

    ClassDB::bind_method(D_METHOD("set_jump_velocity", "vel"), &AAACharacterController::set_jump_velocity);
    ClassDB::bind_method(D_METHOD("get_jump_velocity"), &AAACharacterController::get_jump_velocity);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "jump_velocity"), "set_jump_velocity", "get_jump_velocity");
}

void AAACharacterController::_ready() {
    set_process_input(true);
    set_physics_process(true);
}

void AAACharacterController::_input(const godot::Ref<godot::InputEvent>& event) {
    gamepad_.notify_input_event(event);
}

void AAACharacterController::_physics_process(double delta) {
    const float dt = static_cast<float>(delta);
    const auto in = gamepad_.poll();
    const auto& tuning = gamepad_.tuning();

    // Orbit third-person SpringArm3D pivot via right analog stick
    camera_yaw_ -= in.look_axis.x * tuning.camera_yaw_speed_rad * dt;
    camera_pitch_ = std::clamp(
        camera_pitch_ + in.look_axis.y * tuning.camera_pitch_speed_rad * dt,
        -1.05f, 0.35f);

    if (!camera_pivot_path_.is_empty()) {
        if (auto* pivot = godot::Object::cast_to<godot::Node3D>(get_node_or_null(camera_pivot_path_))) {
            pivot->set_rotation(godot::Vector3(camera_pitch_, camera_yaw_, 0.0f));
        }
    }

    const godot::Vector3 fwd(-std::sin(camera_yaw_), 0.0f, -std::cos(camera_yaw_));
    const godot::Vector3 right(std::cos(camera_yaw_), 0.0f, -std::sin(camera_yaw_));
    const godot::Vector3 wish = right * in.move_axis.x + fwd * in.move_axis.y;

    const bool sprinting = in.is_held(aaa_input::GamepadButton::LeftShoulder) ||
                           in.is_held(aaa_input::GamepadButton::LeftThumb) ||
                           in.right_trigger > 0.50f;
    const float speed = sprinting ? sprint_speed_ : walk_speed_;

    godot::Vector3 vel = get_velocity();
    vel.x = wish.x * speed;
    vel.z = wish.z * speed;

    if (is_on_floor()) {
        if (!was_on_floor_ && vel.y < -6.0f) {
            gamepad_.trigger_rumble(aaa_input::RumblePreset::HeavyLanding);
        }
        if (in.just_pressed(aaa_input::GamepadButton::SouthA)) {
            vel.y = jump_velocity_;
            gamepad_.trigger_rumble(aaa_input::RumblePreset::LightTap);
        }
    } else {
        vel.y -= gravity_ * dt;
    }

    if (in.just_pressed(aaa_input::GamepadButton::EastB)) {
        const godot::Vector3 dash_dir = (wish.length_squared() > 0.01f) ? wish.normalized() : fwd;
        vel.x = dash_dir.x * (sprint_speed_ * 1.8f);
        vel.z = dash_dir.z * (sprint_speed_ * 1.8f);
        gamepad_.trigger_rumble(aaa_input::RumblePreset::DashBurst);
    }

    was_on_floor_ = is_on_floor();
    set_velocity(vel);
    move_and_slide();
}

}  // namespace aaa_godot
