#ifndef MESH_MARCHING_CUBES_H
#define MESH_MARCHING_CUBES_H

#include "../volume/tsdf.h"
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace recon::mesh {

struct Vertex {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float nx = 0.0f;
    float ny = 0.0f;
    float nz = 0.0f;
};

struct Triangle {
    int v0 = 0;
    int v1 = 0;
    int v2 = 0;
};

// Local geometry for one sparse TSDF block. Triangle indices are local.
struct MeshSegment {
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
    uint64_t source_revision = 0;
};

class MeshCache {
public:
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
    std::unordered_map<recon::volume::BlockIndex, MeshSegment,
                       recon::volume::BlockIndexHash> segments;

    // Rebuilds global arrays from local segments after only changed segments are remeshed.
    void rebuildFlattenedMesh();
    size_t segmentCount() const { return segments.size(); }
};

// Extracts the zero-isosurface cells owned by block. Cells whose positive boundary
// samples are absent are skipped instead of creating phantom geometry.
bool extract_mesh_for_block(
    const recon::volume::TsdfVolume& volume,
    const recon::volume::BlockIndex& block,
    MeshSegment& out_segment
);

// Re-meshes only blocks whose TSDF revision differs from the cache's segment revision.
bool update_mesh_cache(const recon::volume::TsdfVolume& volume, MeshCache& mesh_cache);

} // namespace recon::mesh

#endif // MESH_MARCHING_CUBES_H
