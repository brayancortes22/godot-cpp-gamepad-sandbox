#include <cmath>
#include <cstdlib>
#include <iostream>

#include "integrations/unreal_plugin/AuroraController/Source/AuroraController/Public/AuroraStickMath.h"

#define REQUIRE(cond)                                                                      \
    do {                                                                                   \
        if (!(cond)) {                                                                     \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << " -> " #cond << "\n"; \
            std::exit(1);                                                                  \
        }                                                                                  \
    } while (false)

namespace {

void test_inner_and_outer_deadzone() {
    // Inside inner deadzone -> exact zero
    const auto z = AuroraStickMath::ShapeStick2D(0.08f, -0.09f, 0.14f, 0.95f, 2.2f);
    REQUIRE(z.X == 0.0f && z.Y == 0.0f);

    // At outer deadzone (0.95) -> reaches full magnitude 1.0 even on worn sticks
    const auto full = AuroraStickMath::ShapeStick2D(0.95f, 0.0f, 0.14f, 0.95f, 2.2f);
    REQUIRE(std::abs(full.X - 1.0f) < 1e-4f && std::abs(full.Y) < 1e-4f);

    // Higher exponent produces gentler micro-aim near center
    const auto linear = AuroraStickMath::ShapeStick2D(0.55f, 0.0f, 0.14f, 0.95f, 1.0f);
    const auto curved = AuroraStickMath::ShapeStick2D(0.55f, 0.0f, 0.14f, 0.95f, 2.2f);
    REQUIRE(curved.X > 0.0f && curved.X < linear.X);
}

void test_fps_independent_smoothing() {
    // 1 step at 60Hz vs 2 steps at 120Hz must converge to identical smoothed output
    float s60 = 0.0f;
    const float a60 = AuroraStickMath::ComputeSmoothingAlpha(12.0f, 1.0f / 60.0f);
    s60 = s60 + (1.0f - s60) * a60;

    float s120 = 0.0f;
    const float a120 = AuroraStickMath::ComputeSmoothingAlpha(12.0f, 1.0f / 120.0f);
    s120 = s120 + (1.0f - s120) * a120;
    s120 = s120 + (1.0f - s120) * a120;

    REQUIRE(std::abs(s60 - s120) < 1e-5f);
    REQUIRE(AuroraStickMath::ComputeSmoothingAlpha(0.0f, 1.0f / 60.0f) == 1.0f);
}

void test_rumble_presets_and_scale() {
    const auto none = AuroraStickMath::ResolveRumblePreset(0, 1.0f);
    REQUIRE(none.DurationSec == 0.0f && none.LowFreq == 0.0f && none.HighFreq == 0.0f);

    const auto dash_half = AuroraStickMath::ResolveRumblePreset(2, 0.5f);
    REQUIRE(dash_half.DurationSec > 0.10f);
    REQUIRE(std::abs(dash_half.LowFreq - 0.275f) < 1e-4f);
    REQUIRE(std::abs(dash_half.HighFreq - 0.40f) < 1e-4f);
}

}  // namespace

int main() {
    test_inner_and_outer_deadzone();
    test_fps_independent_smoothing();
    test_rumble_presets_and_scale();
    std::cout << "[PASS] All 3 AuroraController UE5 plugin math & rumble tests succeeded.\n";
    return 0;
}
