#include "xinput_backend.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <xinput.h>

#include <algorithm>
#include <cmath>
#include <sstream>

namespace aaa_sandbox {

XInputBackend::~XInputBackend() noexcept {
    stop_all_rumble();
}

float XInputBackend::normalize_stick(int16_t value) noexcept {
    if (value >= 0) {
        return static_cast<float>(value) / 32767.0f;
    }
    return std::max(-1.0f, static_cast<float>(value) / 32768.0f);
}

aaa_input::GamepadRawState XInputBackend::poll_active() noexcept {
    std::array<XINPUT_STATE, kMaxSlots> states{};
    std::array<bool, kMaxSlots> connected{};

    for (uint8_t i = 0; i < kMaxSlots; ++i) {
        ZeroMemory(&states[i], sizeof(XINPUT_STATE));
        connected[i] = (XInputGetState(i, &states[i]) == ERROR_SUCCESS);
    }

    // Auto-switch active slot if current slot disconnected OR another slot has active input.
    if (!connected[active_slot_]) {
        for (uint8_t i = 0; i < kMaxSlots; ++i) {
            if (connected[i]) {
                active_slot_ = i;
                break;
            }
        }
    } else {
        for (uint8_t i = 0; i < kMaxSlots; ++i) {
            if (i == active_slot_ || !connected[i]) continue;
            const auto& gp = states[i].Gamepad;
            const bool active_input =
                gp.wButtons != 0 || gp.bLeftTrigger > 32 || gp.bRightTrigger > 32 ||
                std::abs(gp.sThumbLX) > 9000 || std::abs(gp.sThumbLY) > 9000;
            if (active_input) {
                stop_all_rumble();
                active_slot_ = i;
                break;
            }
        }
    }

    aaa_input::GamepadRawState out{};
    out.slot_index = active_slot_;
    if (!connected[active_slot_]) {
        out.connected = false;
        return out;
    }

    const XINPUT_STATE& st = states[active_slot_];
    out.connected = true;
    out.packet_number = st.dwPacketNumber;
    out.buttons_mask = st.Gamepad.wButtons;
    out.left_stick_x = normalize_stick(st.Gamepad.sThumbLX);
    out.left_stick_y = normalize_stick(st.Gamepad.sThumbLY);
    out.right_stick_x = normalize_stick(st.Gamepad.sThumbRX);
    out.right_stick_y = normalize_stick(st.Gamepad.sThumbRY);
    out.left_trigger = static_cast<float>(st.Gamepad.bLeftTrigger) / 255.0f;
    out.right_trigger = static_cast<float>(st.Gamepad.bRightTrigger) / 255.0f;
    return out;
}

std::array<SlotHardwareInfo, XInputBackend::kMaxSlots> XInputBackend::probe_all_slots() const noexcept {
    std::array<SlotHardwareInfo, kMaxSlots> info{};
    for (uint8_t i = 0; i < kMaxSlots; ++i) {
        info[i].slot_index = i;
        XINPUT_STATE st{};
        if (XInputGetState(i, &st) != ERROR_SUCCESS) {
            continue;
        }
        info[i].connected = true;
        info[i].packet_number = st.dwPacketNumber;

        XINPUT_CAPABILITIES caps{};
        if (XInputGetCapabilities(i, 0, &caps) == ERROR_SUCCESS) {
            info[i].dev_type = caps.Type;
            info[i].dev_subtype = caps.SubType;
            info[i].supported_buttons_mask = caps.Gamepad.wButtons;
            info[i].supports_rumble =
                (caps.Vibration.wLeftMotorSpeed != 0 || caps.Vibration.wRightMotorSpeed != 0);
        }

        XINPUT_BATTERY_INFORMATION bat{};
        if (XInputGetBatteryInformation(i, BATTERY_DEVTYPE_GAMEPAD, &bat) == ERROR_SUCCESS) {
            info[i].battery_type = bat.BatteryType;
            info[i].battery_level = bat.BatteryLevel;
        }
    }
    return info;
}

std::string XInputBackend::dump_diagnostics_json() const {
    const auto slots = probe_all_slots();
    std::ostringstream oss;
    oss << "{\"api\":\"xinput1_4\",\"active_slot\":" << static_cast<int>(active_slot_) << ",\"slots\":[";
    for (size_t i = 0; i < slots.size(); ++i) {
        const auto& s = slots[i];
        if (i > 0) oss << ",";
        oss << "{\"slot\":" << static_cast<int>(s.slot_index)
            << ",\"connected\":" << (s.connected ? "true" : "false")
            << ",\"subtype\":" << static_cast<int>(s.dev_subtype)
            << ",\"battery_type\":" << static_cast<int>(s.battery_type)
            << ",\"battery_level\":" << static_cast<int>(s.battery_level)
            << ",\"buttons_mask\":" << s.supported_buttons_mask
            << ",\"rumble\":" << (s.supports_rumble ? "true" : "false")
            << ",\"packet\":" << s.packet_number << "}";
    }
    oss << "]}";
    return oss.str();
}

void XInputBackend::apply_motor_speeds(uint8_t slot, float low_freq, float high_freq) noexcept {
    XINPUT_VIBRATION vib{};
    vib.wLeftMotorSpeed = static_cast<WORD>(std::clamp(low_freq, 0.0f, 1.0f) * 65535.0f);
    vib.wRightMotorSpeed = static_cast<WORD>(std::clamp(high_freq, 0.0f, 1.0f) * 65535.0f);
    XInputSetState(slot, &vib);
}

void XInputBackend::trigger_rumble(const aaa_input::RumbleCommand& cmd) noexcept {
    if (cmd.duration_sec <= 0.0f || (cmd.low_freq_motor <= 0.0f && cmd.high_freq_motor <= 0.0f)) {
        return;
    }
    apply_motor_speeds(active_slot_, cmd.low_freq_motor, cmd.high_freq_motor);
    rumble_remaining_sec_ = cmd.duration_sec;
    rumble_active_ = true;
}

void XInputBackend::update_rumble(float dt_sec) noexcept {
    if (!rumble_active_) return;
    rumble_remaining_sec_ -= std::max(0.0f, dt_sec);
    if (rumble_remaining_sec_ <= 0.0f) {
        apply_motor_speeds(active_slot_, 0.0f, 0.0f);
        rumble_active_ = false;
        rumble_remaining_sec_ = 0.0f;
    }
}

void XInputBackend::stop_all_rumble() noexcept {
    for (uint8_t i = 0; i < kMaxSlots; ++i) {
        apply_motor_speeds(i, 0.0f, 0.0f);
    }
    rumble_active_ = false;
    rumble_remaining_sec_ = 0.0f;
}

}  // namespace aaa_sandbox
