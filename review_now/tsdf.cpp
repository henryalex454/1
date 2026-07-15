#include "tsdf.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <new>
#include <stdexcept>

namespace recon::volume {
namespace {

inline uint32_t hashBlockIndex(int32_t x, int32_t y, int32_t z, uint32_t bucket_count) {
    uint32_t ux = static_cast<uint32_t>(x < 0 ? -x : x);
    uint32_t uy = static_cast<uint32_t>(y < 0 ? -y : y);
    uint32_t uz = static_cast<uint32_t>(z < 0 ? -z : z);
    uint32_t h = ux * 73856093u ^ uy * 19349663u ^ uz * 83492791u;
    return h % bucket_count;
}

inline int32_t floorDivide(int32_t value, int32_t divisor) {
    const int32_t quotient = value / divisor;
    const int32_t remainder = value % divisor;
    return (remainder != 0 && value < 0) ? quotient - 1 : quotient;
}

inline float sampleDepth(const DepthMap& depth, float u, float v) {
    if (depth.width <= 0 || depth.height <= 0 || depth.values.empty()) {
        return 0.0f;
    }

    const float x = std::max(0.0f, std::min(static_cast<float>(depth.width - 1), u));
    const float y = std::max(0.0f, std::min(static_cast<float>(depth.height - 1), v));
    const int x0 = static_cast<int>(std::floor(x));
    const int y0 = static_cast<int>(std::floor(y));
    const int x1 = std::min(depth.width - 1, x0 + 1);
    const int y1 = std::min(depth.height - 1, y0 + 1);
    const float tx = x - static_cast<float>(x0);
    const float ty = y - static_cast<float>(y0);

    const float v00 = depth.values[y0 * depth.width + x0];
    const float v10 = depth.values[y0 * depth.width + x1];
    const float v01 = depth.values[y1 * depth.width + x0];
    const float v11 = depth.values[y1 * depth.width + x1];
    float sample = v00 * (1.0f - tx) * (1.0f - ty) + v10 * tx * (1.0f - ty) + v01 * (1.0f - tx) * ty + v11 * tx * ty;
    if (depth.is_inverse_depth && sample > 1e-6f) {
        sample = 1.0f / sample;
    }
    return sample;
}

} // namespace

TsdfVolume::TsdfVolume(const TsdfConfig& cfg) : config_(cfg) {
    if (cfg.block_size <= 0 || cfg.bucket_count == 0 || cfg.max_blocks == 0) {
        throw std::invalid_argument("TSDF config values must be positive");
    }
    buckets_.resize(cfg.bucket_count);
    pool_ = recon::core::BufferPool::create(16 * 1024 * 1024);
}

TsdfVolume::~TsdfVolume() {
    clearEntries();
}

TsdfHashEntry* TsdfVolume::findEntry(int32_t bx, int32_t by, int32_t bz) const {
    const uint32_t bucket = hashBlockIndex(bx, by, bz, config_.bucket_count);
    TsdfHashEntry* entry = buckets_[bucket].next;
    while (entry != nullptr) {
        if (entry->block_x == bx && entry->block_y == by && entry->block_z == bz) {
            return entry;
        }
        entry = entry->next;
    }
    return nullptr;
}

TsdfHashEntry* TsdfVolume::insertBlock(int32_t bx, int32_t by, int32_t bz) {
    if (block_count_ >= config_.max_blocks) {
        return nullptr;
    }

    const uint32_t bucket = hashBlockIndex(bx, by, bz, config_.bucket_count);
    TsdfHashEntry* entry = new TsdfHashEntry();
    entry->block_x = bx;
    entry->block_y = by;
    entry->block_z = bz;
    entry->block_storage = pool_->acquire(sizeof(TsdfBlock));
    if (!entry->block_storage.isValid()) {
        delete entry;
        return nullptr;
    }

    entry->block = new (entry->block_storage.data()) TsdfBlock();
    entry->revision = next_revision_++;
    entry->next = buckets_[bucket].next;
    buckets_[bucket].next = entry;
    block_count_++;
    return entry;
}

void TsdfVolume::clearEntries() {
    for (auto& bucket : buckets_) {
        TsdfHashEntry* entry = bucket.next;
        while (entry != nullptr) {
            TsdfHashEntry* next = entry->next;
            if (entry->block != nullptr) {
                entry->block->~TsdfBlock();
                entry->block = nullptr;
            }
            delete entry;
            entry = next;
        }
        bucket.next = nullptr;
    }
    block_count_ = 0;
}

TsdfVoxel* TsdfVolume::getVoxel(int32_t vx, int32_t vy, int32_t vz) {
    const int32_t block_size = static_cast<int32_t>(config_.block_size);
    const int32_t bx = floorDivide(vx, block_size);
    const int32_t by = floorDivide(vy, block_size);
    const int32_t bz = floorDivide(vz, block_size);

    TsdfHashEntry* entry = findEntry(bx, by, bz);
    if (entry == nullptr) {
        entry = insertBlock(bx, by, bz);
    }
    if (entry == nullptr || entry->block == nullptr) {
        return nullptr;
    }

    const int32_t lx = vx - bx * block_size;
    const int32_t ly = vy - by * block_size;
    const int32_t lz = vz - bz * block_size;
    if (lx < 0 || lx >= static_cast<int32_t>(config_.block_size) ||
        ly < 0 || ly >= static_cast<int32_t>(config_.block_size) ||
        lz < 0 || lz >= static_cast<int32_t>(config_.block_size)) {
        return nullptr;
    }

    entry->revision = next_revision_++;
    return &entry->block->voxels[(lz * config_.block_size + ly) * config_.block_size + lx];
}

const TsdfVoxel* TsdfVolume::getVoxel(int32_t vx, int32_t vy, int32_t vz) const {
    const int32_t block_size = static_cast<int32_t>(config_.block_size);
    const int32_t bx = floorDivide(vx, block_size);
    const int32_t by = floorDivide(vy, block_size);
    const int32_t bz = floorDivide(vz, block_size);

    TsdfHashEntry* entry = const_cast<TsdfVolume*>(this)->findEntry(bx, by, bz);
    if (entry == nullptr) {
        return nullptr;
    }
    if (entry->block == nullptr) {
        return nullptr;
    }

    const int32_t lx = vx - bx * block_size;
    const int32_t ly = vy - by * block_size;
    const int32_t lz = vz - bz * block_size;
    if (lx < 0 || lx >= static_cast<int32_t>(config_.block_size) ||
        ly < 0 || ly >= static_cast<int32_t>(config_.block_size) ||
        lz < 0 || lz >= static_cast<int32_t>(config_.block_size)) {
        return nullptr;
    }

    return &entry->block->voxels[(lz * config_.block_size + ly) * config_.block_size + lx];
}

void TsdfVolume::markBlockDirty(const BlockIndex& block) {
    if (TsdfHashEntry* entry = findEntry(block.x, block.y, block.z)) {
        entry->revision = next_revision_++;
    }
}

uint64_t TsdfVolume::blockRevision(const BlockIndex& block) const {
    const TsdfHashEntry* entry = findEntry(block.x, block.y, block.z);
    return entry == nullptr ? 0 : entry->revision;
}

std::vector<BlockIndex> TsdfVolume::blockIndices() const {
    std::vector<BlockIndex> result;
    result.reserve(block_count_);
    for (const auto& bucket : buckets_) {
        for (const TsdfHashEntry* entry = bucket.next; entry != nullptr; entry = entry->next) {
            result.push_back({entry->block_x, entry->block_y, entry->block_z});
        }
    }
    return result;
}

bool TsdfVolume::integrateDepthMap(const DepthMap& depth, const recon::core::Matrix4& pose, const CameraIntrinsics& intrinsics) {
    if (depth.width <= 0 || depth.height <= 0 || depth.values.empty()) {
        return false;
    }

    for (int32_t vz = -config_.voxel_extent; vz <= config_.voxel_extent; ++vz) {
        for (int32_t vy = -config_.voxel_extent; vy <= config_.voxel_extent; ++vy) {
            for (int32_t vx = -config_.voxel_extent; vx <= config_.voxel_extent; ++vx) {
                const recon::core::Vector3 world_point(
                    static_cast<float>(vx) * config_.voxel_size_m,
                    static_cast<float>(vy) * config_.voxel_size_m,
                    static_cast<float>(vz) * config_.voxel_size_m);
                const recon::core::Vector3 cam_point = pose.inverseRigid().transformPoint(world_point);

                if (cam_point.z <= 0.0f) {
                    continue;
                }

                float u = 0.0f;
                float v = 0.0f;
                if (!recon::core::project(cam_point, intrinsics.fx, intrinsics.fy, intrinsics.cx, intrinsics.cy, u, v)) {
                    continue;
                }

                if (u < 0.0f || v < 0.0f || u >= depth.width || v >= depth.height) {
                    continue;
                }

                const float z_frame = sampleDepth(depth, u, v);
                if (z_frame <= 0.0f) {
                    continue;
                }

                const float z_voxel = cam_point.z;
                const float sdf = z_frame - z_voxel;
                if (std::abs(sdf) > config_.truncation_distance_m) {
                    continue;
                }

                const float tsdf_new = std::clamp(sdf / config_.truncation_distance_m, -1.0f, 1.0f);
                TsdfVoxel* voxel = getVoxel(vx, vy, vz);
                if (voxel == nullptr) {
                    continue;
                }

                const float new_weight = std::min(voxel->weight + 1.0f, config_.max_weight);
                voxel->tsdf = (voxel->tsdf * voxel->weight + tsdf_new) / std::max(1.0f, new_weight);
                voxel->weight = new_weight;

                const int32_t block_size = static_cast<int32_t>(config_.block_size);
                const int32_t bx = floorDivide(vx, block_size);
                const int32_t by = floorDivide(vy, block_size);
                const int32_t bz = floorDivide(vz, block_size);
                markBlockDirty({bx, by, bz});
            }
        }
    }

    return true;
}

bool integrate_depth_map(
    const DepthMap& depth,
    const recon::core::Matrix4& pose,
    const CameraIntrinsics& intrinsics,
    TsdfVolume& volume) {
    return volume.integrateDepthMap(depth, pose, intrinsics);
}

} // namespace recon::volume
