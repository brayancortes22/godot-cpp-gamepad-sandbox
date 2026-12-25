#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace AuroraStickMath {

struct FStick2D {
    float X = 0.0f;
    float Y = 0.0f;
};

struct FRumbleSpec {
    float LowFreq = 0.0f;   // Left large motor [0..1]
    float HighFreq = 0.0f;  // Right small motor [0..1]
    float DurationSec = 0.0f;
};

// Scaled radial deadzone with inner + outer clamping and response curve exponent.
// Engine-agnostic so both UE5 runtime and standalone C++20 unit tests execute identical math.
inline FStick2D ShapeStick2D(
    float RawX,
    float RawY,
    float InnerDeadZone,
    float OuterDeadZone,
    float Exponent) noexcept {
    const float SafeInner = std::clamp(InnerDeadZone, 0.0f, 0.90f);
    const float SafeOuter = std::clamp(OuterDeadZone, SafeInner + 0.05f, 1.0f);
    const float SafeExp = std::clamp(Exponent, 0.1f, 5.0f);

    const float Magnitude = std::hypot(RawX, RawY);
    if (Magnitude <= SafeInner || Magnitude <= 1e-6f) {
        return {0.0f, 0.0f};
    }

    const float Normalized = std::clamp((Magnitude - SafeInner) / (SafeOuter - SafeInner), 0.0f, 1.0f);
    const float Curved = std::pow(Normalized, SafeExp);
    const float Scale = Curved / Magnitude;
    return {RawX * Scale, RawY * Scale};
}

// Frame-rate independent exponential smoothing blend factor.
inline float ComputeSmoothingAlpha(float SmoothingSpeed, float DeltaSeconds) noexcept {
    if (SmoothingSpeed <= 0.0f || DeltaSeconds <= 0.0f) {
        return 1.0f;
    }
    return 1.0f - std::exp(-SmoothingSpeed * DeltaSeconds);
}

inline FRumbleSpec ResolveRumblePreset(uint8_t PresetIndex, float FeedbackScale) noexcept {
    const float Scale = std::clamp(FeedbackScale, 0.0f, 1.0f);
    FRumbleSpec Base{};
    switch (PresetIndex) {
        case 1: Base = {0.18f, 0.45f, 0.08f}; break;  // LightTap
        case 2: Base = {0.55f, 0.80f, 0.16f}; break;  // DashBurst
        case 3: Base = {0.85f, 0.35f, 0.20f}; break;  // HeavyLanding
        case 4: Base = {0.35f, 0.70f, 0.24f}; break;  // ScanPulse
        default: return {0.0f, 0.0f, 0.0f};
    }
    Base.LowFreq *= Scale;
    Base.HighFreq *= Scale;
    return Base;
}

}  // namespace AuroraStickMath
