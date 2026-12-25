#include "godot_gamepad_bridge.hpp"

#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>

namespace aaa_godot {

GodotGamepadBridge::GodotGamepadBridge(aaa_input::GamepadTuningConfig tuning) noexcept
    : normalizer_(tuning) {}

void GodotGamepadBridge::notify_input_event(const godot::Ref<godot::InputEvent>& event) noexcept {
    if (event.is_null()) return;
    if (godot::Object::cast_to<godot::InputEventJoypadButton>(event.ptr()) != nullptr ||
        godot::Object::cast_to<godot::InputEventJoypadMotion>(event.ptr()) != nullptr) {
        active_device_ = event->get_device();
        return;
    }
    if (godot::Object::cast_to<godot::InputEventKey>(event.ptr()) != nullptr ||
        godot::Object::cast_to<godot::InputEventMouseButton>(event.ptr()) != nullptr ||
        godot::Object::cast_to<godot::InputEventMouseMotion>(event.ptr()) != nullptr) {
        keyboard_mouse_seen_this_frame_ = true;
    }
}

uint16_t GodotGamepadBridge::read_button_mask(godot::Input* input, int device_id) noexcept {
    using aaa_input::GamepadButton;
    struct Pair { godot::JoyButton godot_btn; GamepadButton core_btn; };
    static constexpr Pair kMap[] = {
        {godot::JOY_BUTTON_DPAD_UP, GamepadButton::DpadUp},
        {godot::JOY_BUTTON_DPAD_DOWN, GamepadButton::DpadDown},
        {godot::JOY_BUTTON_DPAD_LEFT, GamepadButton::DpadLeft},
        {godot::JOY_BUTTON_DPAD_RIGHT, GamepadButton::DpadRight},
        {godot::JOY_BUTTON_START, GamepadButton::Start},
        {godot::JOY_BUTTON_BACK, GamepadButton::Back},
        {godot::JOY_BUTTON_LEFT_STICK, GamepadButton::LeftThumb},
        {godot::JOY_BUTTON_RIGHT_STICK, GamepadButton::RightThumb},
        {godot::JOY_BUTTON_LEFT_SHOULDER, GamepadButton::LeftShoulder},
        {godot::JOY_BUTTON_RIGHT_SHOULDER, GamepadButton::RightShoulder},
        {godot::JOY_BUTTON_A, GamepadButton::SouthA},
        {godot::JOY_BUTTON_B, GamepadButton::EastB},
        {godot::JOY_BUTTON_X, GamepadButton::WestX},
        {godot::JOY_BUTTON_Y, GamepadButton::NorthY},
    };
    uint16_t mask = 0;
    for (const auto& entry : kMap) {
        if (input->is_joy_button_pressed(device_id, entry.godot_btn)) {
            mask |= static_cast<uint16_t>(entry.core_btn);
        }
    }
    return mask;
}

aaa_input::GamepadProcessedState GodotGamepadBridge::poll(int preferred_device) noexcept {
    godot::Input* input = godot::Input::get_singleton();
    aaa_input::GamepadRawState raw{};

    if (input != nullptr) {
        const godot::TypedArray<int32_t> pads = input->get_connected_joypads();
        if (pads.size() > 0) {
            const int chosen = (preferred_device >= 0) ? preferred_device : active_device_;
            bool chosen_online = false;
            for (int i = 0; i < pads.size(); ++i) {
                if (static_cast<int>(pads[i]) == chosen) {
                    chosen_online = true;
                    break;
                }
            }
            active_device_ = chosen_online ? chosen : static_cast<int>(pads[0]);

            raw.connected = true;
            raw.slot_index = static_cast<uint8_t>(active_device_);
            raw.buttons_mask = read_button_mask(input, active_device_);
            // Godot joypad Y axis is negative-up; negate to match core +Y = forward/up.
            raw.left_stick_x = input->get_joy_axis(active_device_, godot::JOY_AXIS_LEFT_X);
            raw.left_stick_y = -input->get_joy_axis(active_device_, godot::JOY_AXIS_LEFT_Y);
            raw.right_stick_x = input->get_joy_axis(active_device_, godot::JOY_AXIS_RIGHT_X);
            raw.right_stick_y = -input->get_joy_axis(active_device_, godot::JOY_AXIS_RIGHT_Y);
            raw.left_trigger = input->get_joy_axis(active_device_, godot::JOY_AXIS_TRIGGER_LEFT);
            raw.right_trigger = input->get_joy_axis(active_device_, godot::JOY_AXIS_TRIGGER_RIGHT);
        }
    }

    const bool kb = keyboard_mouse_seen_this_frame_;
    keyboard_mouse_seen_this_frame_ = false;
    return normalizer_.process(raw, kb);
}

void GodotGamepadBridge::trigger_rumble(aaa_input::RumblePreset preset) const noexcept {
    godot::Input* input = godot::Input::get_singleton();
    if (input == nullptr) return;
    const auto cmd = aaa_input::GamepadNormalizer::preset_to_rumble(preset);
    if (cmd.duration_sec <= 0.0f) return;
    // IMPORTANT: Godot signature is start_joy_vibration(device, weak_high_freq, strong_low_freq, duration).
    input->start_joy_vibration(active_device_, cmd.high_freq_motor, cmd.low_freq_motor, cmd.duration_sec);
}

void GodotGamepadBridge::stop_rumble() const noexcept {
    godot::Input* input = godot::Input::get_singleton();
    if (input != nullptr) {
        input->stop_joy_vibration(active_device_);
    }
}

godot::String GodotGamepadBridge::active_device_name() const {
    godot::Input* input = godot::Input::get_singleton();
    if (input == nullptr) return "";
    return input->get_joy_name(active_device_);
}

}  // namespace aaa_godot
