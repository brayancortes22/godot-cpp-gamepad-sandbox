#include "glb_mesh_loader.hpp"

#include <cctype>
#include <cstring>
#include <fstream>
#include <string_view>

namespace aaa_sandbox {

namespace {

struct BufferView {
    size_t byte_offset = 0;
    size_t byte_length = 0;
    size_t byte_stride = 0;
};

struct Accessor {
    int buffer_view = -1;
    size_t byte_offset = 0;
    int component_type = 0;
    size_t count = 0;
};

std::string_view extract_block(std::string_view src, size_t start_pos, char open_ch, char close_ch) {
    if (start_pos >= src.size() || src[start_pos] != open_ch) return {};
    int depth = 0;
    bool in_str = false;
    for (size_t i = start_pos; i < src.size(); ++i) {
        const char c = src[i];
        if (c == '"' && (i == 0 || src[i - 1] != '\\')) {
            in_str = !in_str;
            continue;
        }
        if (in_str) continue;
        if (c == open_ch) ++depth;
        else if (c == close_ch && --depth == 0) {
            return src.substr(start_pos, i - start_pos + 1);
        }
    }
    return {};
}

std::string_view find_key_value_block(std::string_view obj, std::string_view key, char open_ch, char close_ch) {
    const std::string needle = "\"" + std::string(key) + "\"";
    const size_t pos = obj.find(needle);
    if (pos == std::string_view::npos) return {};
    const size_t colon = obj.find(':', pos + needle.size());
    if (colon == std::string_view::npos) return {};
    size_t idx = colon + 1;
    while (idx < obj.size() && std::isspace(static_cast<unsigned char>(obj[idx]))) ++idx;
    return extract_block(obj, idx, open_ch, close_ch);
}

bool find_int_field(std::string_view obj, std::string_view key, int& out_val) {
    const std::string needle = "\"" + std::string(key) + "\"";
    const size_t pos = obj.find(needle);
    if (pos == std::string_view::npos) return false;
    const size_t colon = obj.find(':', pos + needle.size());
    if (colon == std::string_view::npos) return false;
    size_t idx = colon + 1;
    while (idx < obj.size() && std::isspace(static_cast<unsigned char>(obj[idx]))) ++idx;
    if (idx >= obj.size() || (!std::isdigit(static_cast<unsigned char>(obj[idx])) && obj[idx] != '-')) {
        return false;
    }
    out_val = std::stoi(std::string(obj.substr(idx, 16)));
    return true;
}

std::vector<std::string_view> split_objects_in_array(std::string_view arr) {
    std::vector<std::string_view> result;
    if (arr.size() < 2 || arr.front() != '[') return result;
    bool in_str = false;
    for (size_t i = 1; i + 1 < arr.size(); ++i) {
        if (arr[i] == '"' && arr[i - 1] != '\\') {
            in_str = !in_str;
            continue;
        }
        if (in_str) continue;
        if (arr[i] == '{') {
            const auto blk = extract_block(arr, i, '{', '}');
            if (!blk.empty()) {
                result.push_back(blk);
                i += blk.size() - 1;
            }
        }
    }
    return result;
}

std::array<float, 4> parse_color4(std::string_view arr_blk) {
    std::array<float, 4> col{0.75f, 0.78f, 0.84f, 1.0f};
    if (arr_blk.size() < 2) return col;
    size_t idx = 1;
    for (int c = 0; c < 4 && idx < arr_blk.size(); ++c) {
        while (idx < arr_blk.size() && (std::isspace(static_cast<unsigned char>(arr_blk[idx])) || arr_blk[idx] == ',')) ++idx;
        size_t end = idx;
        while (end < arr_blk.size() && arr_blk[end] != ',' && arr_blk[end] != ']') ++end;
        if (end > idx) {
            col[c] = std::stof(std::string(arr_blk.substr(idx, end - idx)));
        }
        idx = end + 1;
    }
    return col;
}

bool read_vec3_accessor(
    const Accessor& acc,
    const std::vector<BufferView>& views,
    const std::vector<uint8_t>& bin,
    std::vector<float>& out) {
    if (acc.buffer_view < 0 || static_cast<size_t>(acc.buffer_view) >= views.size()) return false;
    if (acc.component_type != 5126) return false;  // GL_FLOAT
    const BufferView& bv = views[acc.buffer_view];
    const size_t stride = (bv.byte_stride >= 12) ? bv.byte_stride : 12;
    const size_t base = bv.byte_offset + acc.byte_offset;
    if (base + acc.count * stride > bin.size()) return false;

    out.resize(acc.count * 3);
    for (size_t i = 0; i < acc.count; ++i) {
        std::memcpy(&out[i * 3], bin.data() + base + i * stride, 12);
    }
    return true;
}

bool read_index_accessor(
    const Accessor& acc,
    const std::vector<BufferView>& views,
    const std::vector<uint8_t>& bin,
    std::vector<uint32_t>& out) {
    if (acc.buffer_view < 0 || static_cast<size_t>(acc.buffer_view) >= views.size()) return false;
    const BufferView& bv = views[acc.buffer_view];
    const size_t base = bv.byte_offset + acc.byte_offset;
    out.resize(acc.count);

    if (acc.component_type == 5123) {  // UNSIGNED_SHORT
        if (base + acc.count * 2 > bin.size()) return false;
        for (size_t i = 0; i < acc.count; ++i) {
            uint16_t v = 0;
            std::memcpy(&v, bin.data() + base + i * 2, 2);
            out[i] = v;
        }
        return true;
    }
    if (acc.component_type == 5125) {  // UNSIGNED_INT
        if (base + acc.count * 4 > bin.size()) return false;
        std::memcpy(out.data(), bin.data() + base, acc.count * 4);
        return true;
    }
    return false;
}

}  // namespace

GlbModel load_glb_model(const std::string& file_path) {
    GlbModel model{};
    std::ifstream file(file_path, std::ios::binary | std::ios::ate);
    if (!file) return model;

    const std::streamsize size = file.tellg();
    if (size < 20) return model;
    file.seekg(0);
    std::vector<uint8_t> data(static_cast<size_t>(size));
    if (!file.read(reinterpret_cast<char*>(data.data()), size)) return model;

    uint32_t magic = 0, version = 0;
    std::memcpy(&magic, data.data(), 4);
    std::memcpy(&version, data.data() + 4, 4);
    if (magic != 0x46546C67u || version != 2u) return model;

    std::string json_str;
    std::vector<uint8_t> bin;
    size_t offset = 12;
    while (offset + 8 <= data.size()) {
        uint32_t chunk_len = 0, chunk_type = 0;
        std::memcpy(&chunk_len, data.data() + offset, 4);
        std::memcpy(&chunk_type, data.data() + offset + 4, 4);
        offset += 8;
        if (offset + chunk_len > data.size()) break;
        if (chunk_type == 0x4E4F534Au) {
            json_str.assign(reinterpret_cast<const char*>(data.data() + offset), chunk_len);
        } else if (chunk_type == 0x004E4942u) {
            bin.assign(data.begin() + static_cast<std::ptrdiff_t>(offset),
                       data.begin() + static_cast<std::ptrdiff_t>(offset + chunk_len));
        }
        offset += chunk_len;
    }
    if (json_str.empty() || bin.empty()) return model;

    const std::string_view root(json_str);
    std::vector<BufferView> views;
    for (auto blk : split_objects_in_array(find_key_value_block(root, "bufferViews", '[', ']'))) {
        BufferView bv{};
        int tmp = 0;
        if (find_int_field(blk, "byteOffset", tmp)) bv.byte_offset = static_cast<size_t>(tmp);
        if (find_int_field(blk, "byteLength", tmp)) bv.byte_length = static_cast<size_t>(tmp);
        if (find_int_field(blk, "byteStride", tmp)) bv.byte_stride = static_cast<size_t>(tmp);
        views.push_back(bv);
    }

    std::vector<Accessor> accessors;
    for (auto blk : split_objects_in_array(find_key_value_block(root, "accessors", '[', ']'))) {
        Accessor a{};
        int tmp = 0;
        find_int_field(blk, "bufferView", a.buffer_view);
        if (find_int_field(blk, "byteOffset", tmp)) a.byte_offset = static_cast<size_t>(tmp);
        find_int_field(blk, "componentType", a.component_type);
        if (find_int_field(blk, "count", tmp)) a.count = static_cast<size_t>(tmp);
        accessors.push_back(a);
    }

    std::vector<std::array<float, 4>> mat_colors;
    for (auto blk : split_objects_in_array(find_key_value_block(root, "materials", '[', ']'))) {
        const auto pbr = find_key_value_block(blk, "pbrMetallicRoughness", '{', '}');
        const auto col = find_key_value_block(pbr, "baseColorFactor", '[', ']');
        mat_colors.push_back(parse_color4(col));
    }

    for (auto mesh_blk : split_objects_in_array(find_key_value_block(root, "meshes", '[', ']'))) {
        for (auto prim_blk : split_objects_in_array(find_key_value_block(mesh_blk, "primitives", '[', ']'))) {
            const auto attrs = find_key_value_block(prim_blk, "attributes", '{', '}');
            int pos_idx = -1, norm_idx = -1, idx_acc = -1, mat_idx = -1;
            if (!find_int_field(attrs, "POSITION", pos_idx)) continue;
            find_int_field(attrs, "NORMAL", norm_idx);
            find_int_field(prim_blk, "indices", idx_acc);
            find_int_field(prim_blk, "material", mat_idx);

            GlbPrimitive prim{};
            if (pos_idx < 0 || static_cast<size_t>(pos_idx) >= accessors.size()) continue;
            if (!read_vec3_accessor(accessors[pos_idx], views, bin, prim.positions)) continue;
            if (norm_idx >= 0 && static_cast<size_t>(norm_idx) < accessors.size()) {
                (void)read_vec3_accessor(accessors[norm_idx], views, bin, prim.normals);
            }
            if (idx_acc >= 0 && static_cast<size_t>(idx_acc) < accessors.size()) {
                (void)read_index_accessor(accessors[idx_acc], views, bin, prim.indices);
            }
            if (mat_idx >= 0 && static_cast<size_t>(mat_idx) < mat_colors.size()) {
                prim.base_color = mat_colors[mat_idx];
            }
            model.total_vertices += prim.positions.size() / 3;
            model.total_triangles += prim.indices.empty()
                                         ? (prim.positions.size() / 9)
                                         : (prim.indices.size() / 3);
            model.primitives.push_back(std::move(prim));
        }
    }

    model.loaded = !model.primitives.empty();
    return model;
}

}  // namespace aaa_sandbox
