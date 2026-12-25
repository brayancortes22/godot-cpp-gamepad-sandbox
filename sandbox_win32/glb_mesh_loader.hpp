#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace aaa_sandbox {

struct GlbPrimitive {
    std::vector<float> positions;  // 3 floats per vertex
    std::vector<float> normals;    // 3 floats per vertex
    std::vector<uint32_t> indices;
    std::array<float, 4> base_color{0.75f, 0.78f, 0.84f, 1.0f};
};

struct GlbModel {
    std::vector<GlbPrimitive> primitives;
    size_t total_vertices = 0;
    size_t total_triangles = 0;
    bool loaded = false;
};

[[nodiscard]] GlbModel load_glb_model(const std::string& file_path);

}  // namespace aaa_sandbox
