#ifndef VOLUME_TSDF_H
#define VOLUME_TSDF_H

#include "../native_frame.h"
#include "../core/math.h"
#include "../core/memory_pool.h"
#include <cstdint>
#include <memory>
#include <unordered_set>
#include <unordered_map>
#include <vector>

namespace recon::volume {

using CameraPose = recon::core::Matrix4;

struct BlockIndex {
    int32_t x = 0;
    int32_t y = 0;
    int32_t z = 0;

    bool operator==(const BlockIndex& other) const {
        return x == other.x && y == other.y && z == other.z;
    }
};

struct BlockIndexHash {
    size_t operator()(const BlockIndex& index) const {
        const size_t hx = std::hash<int32_t>{}(index.x);
        const size_t hy = std::hash<int32_t>{}(index.y);
        const size_t hz = std::hash<int32_t>{}(index.z);
        return hx ^ (hy << 1) ^ (hz << 2);
    }
};

struct DepthMap {
    int32_t width = 0;
    int32_t height = 0;
    bool is_inverse_depth = false;
    std::vector<float> values;
};

struct TsdfConfig {
    float voxel_size_m = 0.01f;      // meters per voxel
    float truncation_distance_m = 0.04f; // TSDF truncation distance in meters
    float max_weight = 8.0f;        // cap on accumulated weights
    uint32_t max_blocks = 4096;     // upper bound on active sparse blocks
    uint32_t bucket_count = 1024;   // number of hash buckets
    uint32_t block_size = 8;        // voxel cells per block edge
    int32_t voxel_extent = 64;      // sampling extent around the camera for integration
};

struct TsdfVoxel {
    float tsdf = 1.0f;   // default unobserved
    float weight = 0.0f; // accumulated weight
};

struct TsdfBlock {
    TsdfVoxel voxels[8 * 8 * 8]{};
};

struct TsdfHashEntry {
    int32_t block_x = 0;
    int32_t block_y = 0;
    int32_t block_z = 0;
    TsdfBlock* block = nullptr;
    recon::core::PooledBuffer block_storage;
    TsdfHashEntry* next = nullptr;
    uint64_t revision = 0;
};

class TsdfVolume {
public:
    explicit TsdfVolume(const TsdfConfig& cfg);
    ~TsdfVolume();

    bool integrateDepthMap(
        const DepthMap& depth,
        const recon::core::Matrix4& pose,
        const CameraIntrinsics& intrinsics);

    TsdfVoxel* getVoxel(int32_t vx, int32_t vy, int32_t vz);
    const TsdfVoxel* getVoxel(int32_t vx, int32_t vy, int32_t vz) const;

    // Incremented whenever fusion or a caller obtains mutable access to a block.
    // Mesh extraction compares this revision with its cached segment revision.
    void markBlockDirty(const BlockIndex& block);
    uint64_t blockRevision(const BlockIndex& block) const;
    std::vector<BlockIndex> blockIndices() const;

    uint32_t blockCount() const { return block_count_; }
    const TsdfConfig& config() const { return config_; }

private:
    TsdfHashEntry* findEntry(int32_t bx, int32_t by, int32_t bz) const;
    TsdfHashEntry* insertBlock(int32_t bx, int32_t by, int32_t bz);
    void clearEntries();

    TsdfConfig config_;
    std::vector<TsdfHashEntry> buckets_;
    std::vector<TsdfBlock*> block_pool_;
    uint32_t block_count_ = 0;
    std::shared_ptr<recon::core::BufferPool> pool_;
    uint64_t next_revision_ = 1;
};

bool integrate_depth_map(
    const DepthMap& depth,
    const recon::core::Matrix4& pose,
    const CameraIntrinsics& intrinsics,
    TsdfVolume& volume);

} // namespace recon::volume

#endif // VOLUME_TSDF_H
