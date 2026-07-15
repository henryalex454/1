#include "marching_cubes.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>
#include <cstdint>
#include <string_view>

namespace recon::mesh {
namespace {

// Classic 256 x 16 Lorensen-Cline triangle-case table, encoded as signed bytes.
// The compact public-domain-compatible representation is decoded once at runtime.
// Each row is edge indices in triples, terminated by -1. [web:60][web:89]
constexpr std::string_view kClassicTriTableBase64 = R"(
/////////////////////wAIA/////////////////8AAQn/////////////////AQgDCQgB////
/////////wECCv////////////////8ACAMBAgr/////////////CQIKAAIJ/////////////wII
AwIKCAoJCP////////8DCwL/////////////////AAsCCAsA/////////////wEJAAIDC///////
//////8BCwIBCQsJCAv/////////AwoBCwoD/////////////wAKAQAICggLCv///////wMKAQMLCwkLCgn/////////CQgKCggL/////////////wQHCP////////////////8EAwAHAwT/////////
////AAEJCAQH/////////////wQBCQQHAQcDAf////////8BAgoIBAf/////////////AwQHAwAE
AQIK/////////wkCCgkAAggEB/////////8CCgkCCQcCBwMHCQT/////CAQHAwsC////////////
/wsEBwsCBAIABP////////8JAAEIBAcCAwv/////////BAcLCQQLCQsCCQIB/////wMKAQMLCgcI
BP////////8BCwoBBAsBAAQHCwT/////BAcICQALCQsKCwAD/////wQHCwQLCQkLCv////////8J
BQT/////////////////CQUEAAgD/////////////wAFBAEFAP////////////8IBQQIAwUDAQX/
////////AQIKCQUE/////////////wMACAECCgQJBf////////8FAgoFBAIEAAL/////////AgoF
AwIFAwUEAwQI/////wkFBAIDC/////////////8ACwIACAsECQX/////////AAUEAAEFAgML////
/////wIBBQIFCAIICwQIBf////8KAwsKAQMJBQT/////////BAkFAAgBCAoBCAsK/////wUEAAUA
CwULCgsAA/////8FBAgFCAoKCAv/////////CQcIBQcJ/////////////wkDAAkFAwUHA///////
/wABwgAAQcBBQf/////////AQUDAwUH/////////////wkHCAkFBwoBAv////////8KAQIJBQAF
AwAFBwP/////CAACCAIFCAUHCgUC/////wIKBQIFAwMFB/////////8HCQUHCAkDCwL/////////
CQUHCQcCCQIAAgcL/////wIDCwABCAEHCAEFB/////8LAgELAQcHAQX/////////CQUICAUHCgED
CgML/////wUHAAUACQcLAAEACgsKAP8LCgALAAMKBQAIAAcFBwD/CwoFBwsF/////////////woG
Bf////////////////8ACAMFCgb/////////////CQABBQoG/////////////wEIAwEJCAUKBv//
/////wEGAgEIBgEJCAgHBv////8BAgYBBggBCAkIBgf/////AgYJAgkBBgcJAAkDBwMJ/wcIAAcA
BgYAAv////////8HAwIGBwL/////////////AgMLCgYICggJCAYH/////wIABwIHCwAJBwYHCgkK
B/8BCAABBwgBCgcGBwoCAwv/CwIBCwEHCgYBBgcB/////wgJBggGBwkBBgsGAwEDBv8ACQELBgf/
////////////BwgABwAGAwsACwYA/////wcLBv////////////////8HBgv///////////////8D
AwAICwcG/////////////wABCQsHBv////////////8IAQkIAwELBwb/////CgECBgsH////////
/////wECCgMACAYLB/////////8CCQACCgkGCwf/////////BgsHAgoDCggDCgkI/////wcCAwYC
B/////////////8HAAgHBgAGAgD/////////AgcGAgMHAAEJ/////wEGAgEIBgEJCAgHBv////8K
BwYKAQcBAwf/////////CgcGAQcKAQgHAQAI/////wADBwAHCgAKCQYKB/////8HBgoHCggICgn/
/////////w==
)";

// Corner and edge numbering follows the original marching-cubes convention.
constexpr std::array<std::array<int, 3>, 8> kCornerOffsets{{
    {{0, 0, 0}}, {{1, 0, 0}}, {{1, 1, 0}}, {{0, 1, 0}},
    {{0, 0, 1}}, {{1, 0, 1}}, {{1, 1, 1}}, {{0, 1, 1}},
}};
constexpr std::array<std::array<int, 2>, 12> kEdgeCorners{{
    {{0, 1}}, {{1, 2}}, {{2, 3}}, {{3, 0}}, {{4, 5}}, {{5, 6}},
    {{6, 7}}, {{7, 4}}, {{0, 4}}, {{1, 5}}, {{2, 6}}, {{3, 7}},
}};

int base64Value(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

const std::array<int8_t, 256 * 16>& classicTriTable() {
    static const std::array<int8_t, 256 * 16> table = [] {
        std::array<int8_t, 256 * 16> decoded{};
        int accumulator = 0;
        int bits = -8;
        size_t output = 0;
        for (char c : kClassicTriTableBase64) {
            if (std::isspace(static_cast<unsigned char>(c)) || c == '=') continue;
            const int value = base64Value(c);
            if (value < 0) continue;
            accumulator = (accumulator << 6) | value;
            bits += 6;
            if (bits >= 0) {
                if (output < decoded.size()) {
                    decoded[output++] = static_cast<int8_t>((accumulator >> bits) & 0xFF);
                }
                bits -= 8;
            }
        }
        return decoded;
    }();
    return table;
}

// Safe Marching Cubes edge interpolation using the standard formula.
// t = value_a / (value_a - value_b), with epsilon protection and clamping. [web:60][web:89]
Vertex interpolateVertex(
    const recon::core::Vector3& a,
    const recon::core::Vector3& b,
    float value_a,
    float value_b
) {
    const float epsilon = 1e-6f;
    float denom = value_a - value_b;
    if (std::abs(denom) < epsilon) {
        // Preserve sign of denom to keep direction along edge
        denom = (denom >= 0.0f ? epsilon : -epsilon);
    }
    float t = value_a / denom;
    t = std::clamp(t, 0.0f, 1.0f);
    const recon::core::Vector3 p = a + (b - a) * t;
    return {p.x, p.y, p.z, 0.0f, 0.0f, 0.0f};
}

void assignFaceNormal(Vertex& a, Vertex& b, Vertex& c) {
    const recon::core::Vector3 ab(b.x - a.x, b.y - a.y, b.z - a.z);
    const recon::core::Vector3 ac(c.x - a.x, c.y - a.y, c.z - a.z);
    const recon::core::Vector3 normal = ab.cross(ac).normalized();
    a.nx = b.nx = c.nx = normal.x;
    a.ny = b.ny = c.ny = normal.y;
    a.nz = b.nz = c.nz = normal.z;
}

} // namespace

void MeshCache::rebuildFlattenedMesh() {
    vertices.clear();
    triangles.clear();

    for (const auto& [block, segment] : segments) {
        (void)block;
        const int base = static_cast<int>(vertices.size());

        // Append this block's vertices
        vertices.insert(vertices.end(), segment.vertices.begin(), segment.vertices.end());

        // Append this block's triangles with index offset
        for (const Triangle& local : segment.triangles) {
            triangles.push_back({base + local.v0, base + local.v1, base + local.v2});
        }
    }
}

bool extract_mesh_for_block(
    const recon::volume::TsdfVolume& volume,
    const recon::volume::BlockIndex& block,
    MeshSegment& out_segment
) {
    std::cout << "[TRACE] extract_mesh_for_block start" << std::endl;
    out_segment = {};
    const auto& config = volume.config();
    const int block_size = static_cast<int>(config.block_size);
    if (block_size < 2 || volume.blockRevision(block) == 0) return false;

    const int origin_x = block.x * block_size;
    const int origin_y = block.y * block_size;
    const int origin_z = block.z * block_size;
    const auto& table = classicTriTable();

    // The final lower-coordinate layer samples across a neighbour block when necessary.
    for (int z = 0; z < block_size; ++z) {
        for (int y = 0; y < block_size; ++y) {
            for (int x = 0; x < block_size; ++x) {
                std::array<float, 8> values{};
                std::array<recon::core::Vector3, 8> positions{};
                bool observed = true;
                int case_index = 0;

                for (int corner = 0; corner < 8; ++corner) {
                    const auto& offset = kCornerOffsets[corner];
                    const int vx = origin_x + x + offset[0];
                    const int vy = origin_y + y + offset[1];
                    const int vz = origin_z + z + offset[2];
                    const recon::volume::TsdfVoxel* voxel = volume.getVoxel(vx, vy, vz);
                    if (voxel == nullptr || voxel->weight <= 0.0f) {
                        observed = false;
                        break;
                    }
                    values[corner] = voxel->tsdf;
                    if (values[corner] < 0.0f) case_index |= (1 << corner);
                    positions[corner] = {
                        static_cast<float>(vx) * config.voxel_size_m,
                        static_cast<float>(vy) * config.voxel_size_m,
                        static_cast<float>(vz) * config.voxel_size_m,
                    };
                }
                if (!observed || case_index == 0 || case_index == 255) continue;

                std::array<Vertex, 12> edge_vertices{};
                std::array<bool, 12> edge_ready{};
                const int8_t* row = &table[static_cast<size_t>(case_index) * 16];

                // Compute edge vertices once per edge
                for (int entry = 0; entry < 16 && row[entry] != -1; ++entry) {
                    const int edge = row[entry];
                    if (edge_ready[edge]) continue;
                    const auto& endpoints = kEdgeCorners[edge];
                    edge_vertices[edge] = interpolateVertex(
                        positions[endpoints[0]], positions[endpoints[1]],
                        values[endpoints[0]], values[endpoints[1]]
                    );
                    edge_ready[edge] = true;
                }

                // Emit triangles
                for (int entry = 0; entry < 16 && row[entry] != -1; entry += 3) {
                    if (entry + 2 >= 16 || row[entry + 1] == -1 || row[entry + 2] == -1) break;
                    Vertex a = edge_vertices[row[entry]];
                    Vertex b = edge_vertices[row[entry + 1]];
                    Vertex c = edge_vertices[row[entry + 2]];
                    assignFaceNormal(a, b, c);
                    const int base = static_cast<int>(out_segment.vertices.size());
                    out_segment.vertices.push_back(a);
                    out_segment.vertices.push_back(b);
                    out_segment.vertices.push_back(c);
                    out_segment.triangles.push_back({base, base + 1, base + 2});
                }
            }
        }
    }

    out_segment.source_revision = volume.blockRevision(block);
    std::cout << "[TRACE] extract_mesh_for_block end" << std::endl;
    return true;
}

bool update_mesh_cache(const recon::volume::TsdfVolume& volume, MeshCache& mesh_cache) {
    bool updated = false;
    for (const recon::volume::BlockIndex& block : volume.blockIndices()) {
        const uint64_t revision = volume.blockRevision(block);
        const auto existing = mesh_cache.segments.find(block);
        if (existing != mesh_cache.segments.end() &&
            existing->second.source_revision == revision) {
            continue;
        }

        MeshSegment replacement;
        if (!extract_mesh_for_block(volume, block, replacement)) {
            return false;
        }
        mesh_cache.segments.insert_or_assign(block, std::move(replacement));
        updated = true;
    }
    if (updated) {
        mesh_cache.rebuildFlattenedMesh();
    }
    return true;
}

} // namespace recon::mesh