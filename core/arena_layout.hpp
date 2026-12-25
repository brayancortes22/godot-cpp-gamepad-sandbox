#pragma once

#include <algorithm>
#include <array>
#include <cmath>

#include "gamepad_types.hpp"

namespace aaa_input {

struct ArenaBox {
    float min_x = 0.0f;
    float max_x = 0.0f;
    float min_y = 0.0f;
    float max_y = 0.0f;
    float min_z = 0.0f;
    float max_z = 0.0f;
    bool is_cover = false;
};

struct ArenaRamp {
    float min_x = -2.0f;
    float max_x = 2.0f;
    float z_start = -2.0f;  // y = 0.0
    float z_end = -10.0f;   // y = 2.0
    float top_y = 2.0f;
};

// Coordinates match assets/blender/mesh_builders.py after glTF Y-up conversion (x, z_b, -y_b).
struct ArenaLayout {
    static constexpr float kHalfExtent = 19.4f;

    static constexpr std::array<ArenaBox, 8> kSolidBoxes = {{
        // Elevated deck (North)
        {-4.0f, 4.0f, 0.0f, 2.0f, -18.0f, -10.0f, false},
        // 3 Jump platforms (East)
        {6.5f, 9.5f, 0.0f, 0.80f, 0.5f, 3.5f, false},
        {10.5f, 13.5f, 0.0f, 1.50f, -3.5f, -0.5f, false},
        {7.3f, 10.7f, 0.0f, 2.20f, -8.7f, -5.3f, false},
        // 4 Cover blocks (West & South)
        {-8.1f, -5.9f, 0.0f, 1.50f, -3.1f, -0.9f, true},
        {-11.3f, -8.7f, 0.0f, 2.20f, 3.7f, 6.3f, true},
        {3.4f, 6.6f, 0.0f, 1.30f, 8.3f, 9.7f, true},
        {-5.0f, -3.0f, 0.0f, 1.80f, 9.0f, 11.0f, true},
    }};

    static constexpr ArenaRamp kRamp{-2.0f, 2.0f, -2.0f, -10.0f, 2.0f};

    static constexpr ArenaBox kRumblePad{-6.5f, -3.5f, 0.0f, 0.15f, 1.5f, 4.5f, false};

    [[nodiscard]] static bool is_inside_rumble_pad(Vec3 pos) noexcept {
        return pos.x >= kRumblePad.min_x && pos.x <= kRumblePad.max_x &&
               pos.z >= kRumblePad.min_z && pos.z <= kRumblePad.max_z &&
               pos.y <= 0.35f;
    }

    [[nodiscard]] static float sample_support_height(float x, float z, float foot_y, float radius) noexcept {
        float best_y = 0.0f;

        if (x >= kRamp.min_x - radius && x <= kRamp.max_x + radius &&
            z <= kRamp.z_start && z >= kRamp.z_end) {
            const float t = std::clamp((kRamp.z_start - z) / (kRamp.z_start - kRamp.z_end), 0.0f, 1.0f);
            const float ramp_y = t * kRamp.top_y;
            if (foot_y + 0.45f >= ramp_y) {
                best_y = std::max(best_y, ramp_y);
            }
        }

        for (const auto& b : kSolidBoxes) {
            if (x >= b.min_x - radius && x <= b.max_x + radius &&
                z >= b.min_z - radius && z <= b.max_z + radius) {
                if (foot_y + 0.35f >= b.max_y) {
                    best_y = std::max(best_y, b.max_y);
                }
            }
        }
        return best_y;
    }

    static void resolve_horizontal_collisions(Vec3& pos, float radius) noexcept {
        pos.x = std::clamp(pos.x, -kHalfExtent, kHalfExtent);
        pos.z = std::clamp(pos.z, -kHalfExtent, kHalfExtent);

        for (const auto& b : kSolidBoxes) {
            if (pos.y + 0.25f >= b.max_y) {
                continue;  // Standing on top of this block
            }
            const float closest_x = std::clamp(pos.x, b.min_x, b.max_x);
            const float closest_z = std::clamp(pos.z, b.min_z, b.max_z);
            const float dx = pos.x - closest_x;
            const float dz = pos.z - closest_z;
            const float dist_sq = dx * dx + dz * dz;
            if (dist_sq < radius * radius) {
                if (dist_sq > 1e-6f) {
                    const float dist = std::sqrt(dist_sq);
                    const float push = radius - dist;
                    pos.x += (dx / dist) * push;
                    pos.z += (dz / dist) * push;
                } else {
                    const float left = std::abs(pos.x - b.min_x);
                    const float right = std::abs(b.max_x - pos.x);
                    const float back = std::abs(pos.z - b.min_z);
                    const float front = std::abs(b.max_z - pos.z);
                    const float m = std::min({left, right, back, front});
                    if (m == left) pos.x = b.min_x - radius;
                    else if (m == right) pos.x = b.max_x + radius;
                    else if (m == back) pos.z = b.min_z - radius;
                    else pos.z = b.max_z + radius;
                }
            }
        }
    }
};

}  // namespace aaa_input
