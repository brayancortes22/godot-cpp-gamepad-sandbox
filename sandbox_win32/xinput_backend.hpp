#pragma once

#include <array>
#include <cstdint>
#include <string>

#include "core/gamepad_types.hpp"

namespace aaa_sandbox {

struct SlotHardwareInfo {
    uint8_t slot_index = 0;
    bool connected = false;
    uint8_t dev_type = 0;
    uint8_t dev_subtype = 0;
    uint8_t battery_type = 0;
    uint8_t battery_level = 0;
    uint16_t supported_buttons_mask = 0;
    bool supports_rumble = false;
    uint32_t packet_number = 0;
};

class XInputBackend {
public:
    static constexpr uint8_t kMaxSlots = 4;

    XInputBackend() noexcept = default;
    ~XInputBackend() noexcept;

    XInputBackend(const XInputBackend&) = delete;
    XInputBackend& operator=(const XInputBackend&) = delete;

    // Polls all 4 XInput slots (supports physical Xbox + virtual ViGEm/phone XInput hot-plug).
    [[nodiscard]] aaa_input::GamepadRawState poll_active() noexcept;

    [[nodiscard]] std::array<SlotHardwareInfo, kMaxSlots> probe_all_slots() const noexcept;
    [[nodiscard]] std::string dump_diagnostics_json() const;

    void trigger_rumble(const aaa_input::RumbleCommand& cmd) noexcept;
    void update_rumble(float dt_sec) noexcept;
    void stop_all_rumble() noexcept;

    [[nodiscard]] uint8_t active_slot() const noexcept { return active_slot_; }

private:
    static float normalize_stick(int16_t value) noexcept;
    void apply_motor_speeds(uint8_t slot, float low_freq, float high_freq) noexcept;

    uint8_t active_slot_ = 0;
    float rumble_remaining_sec_ = 0.0f;
    bool rumble_active_ = false;
};

}  // namespace aaa_sandbox
