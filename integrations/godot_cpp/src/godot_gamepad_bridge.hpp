#pragma once

#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/input_event_joypad_button.hpp>
#include <godot_cpp/classes/input_event_joypad_motion.hpp>
#include <godot_cpp/variant/string.hpp>

#include "core/gamepad_normalizer.hpp"
#include "core/gamepad_types.hpp"

namespace aaa_godot {

// Bridges Godot 4 / Aurora Engine Input singleton (SDL3 backend) into core::GamepadNormalizer.
// NEVER call Win32 XInputGetState directly in Godot gameplay: Godot already manages XInput,
// DualSense, Switch Pro, Steam Deck, virtual XInput controllers, and hot-plug cross-platform.
class GodotGamepadBridge {
public:
    explicit GodotGamepadBridge(aaa_input::GamepadTuningConfig tuning = {}) noexcept;

    [[nodiscard]] aaa_input::GamepadProcessedState poll(int preferred_device = -1) noexcept;
    void notify_input_event(const godot::Ref<godot::InputEvent>& event) noexcept;
    void trigger_rumble(aaa_input::RumblePreset preset) const noexcept;
    void stop_rumble() const noexcept;

    [[nodiscard]] int active_device_id() const noexcept { return active_device_; }
    [[nodiscard]] godot::String active_device_name() const;
    [[nodiscard]] const aaa_input::GamepadTuningConfig& tuning() const noexcept { return normalizer_.config(); }
    void set_tuning(const aaa_input::GamepadTuningConfig& cfg) noexcept { normalizer_.set_config(cfg); }

private:
    static uint16_t read_button_mask(godot::Input* input, int device_id) noexcept;

    aaa_input::GamepadNormalizer normalizer_;
    int active_device_ = 0;
    bool keyboard_mouse_seen_this_frame_ = false;
};

}  // namespace aaa_godot
