#ifndef MATCHING_COST_VOLUME_H
#define MATCHING_COST_VOLUME_H

#include "../native_frame.h"
#include "../core/math.h"
#include "../core/memory_pool.h"
#include "census.h"
#include <vector>
#include <memory>

namespace recon::matching {

struct CostVolumeConfig {
    int32_t width = 0;
    int32_t height = 0;
    int32_t num_depth_levels = 0;
    float min_inverse_depth = 0.0f;
    float max_inverse_depth = 0.0f;
};

struct CostVolume {
    CostVolumeConfig config;
    
    // Memory pooling alignment
    recon::core::PooledBuffer pooled_storage;
    std::vector<float> vector_storage;
    float* data = nullptr; // Raw pointer to the allocated memory (either from vector or pooled_storage)

    /**
     * Resizes the cost volume. If a BufferPool is provided, it acquires a pooled buffer.
     * Otherwise, it allocates standard heap storage inside vector_storage.
     */
    void resize(const CostVolumeConfig& cfg, std::shared_ptr<recon::core::BufferPool> pool = nullptr);

    /**
     * Indexing helper to get the cost at (x, y, d).
     * Returns a high penalty if index is out of bounds or unallocated.
     */
    inline float get_cost(int32_t x, int32_t y, int32_t d) const {
        if (!data || x < 0 || x >= config.width || y < 0 || y >= config.height || d < 0 || d >= config.num_depth_levels) {
            return 1e6f;
        }
        return data[(y * config.width + x) * config.num_depth_levels + d];
    }

    /**
     * Indexing helper to set the cost at (x, y, d).
     */
    inline void set_cost(int32_t x, int32_t y, int32_t d, float val) {
        if (data && x >= 0 && x < config.width && y >= 0 && y < config.height && d >= 0 && d < config.num_depth_levels) {
            data[(y * config.width + x) * config.num_depth_levels + d] = val;
        }
    }
};

struct MultiViewContext {
    NativeFrame reference_frame;
    recon::core::Matrix4 reference_pose; // T_w_ref: Reference-camera to world transform

    std::vector<NativeFrame> source_frames;
    std::vector<recon::core::Matrix4> source_poses; // T_w_src[i]: Source-camera to world transforms
};

/**
 * Builds the multi-view matching cost volume based on Census descriptors and projective geometry.
 * Poses are represented in camera-to-world (T_w_c) coordinate conventions.
 * If a BufferPool is passed, memory is recycled through it.
 */
bool build_cost_volume_scalar(
    const MultiViewContext& ctx,
    const CostVolumeConfig& cfg,
    CensusWindowSize window_size,
    CostVolume& out_volume,
    std::shared_ptr<recon::core::BufferPool> pool = nullptr
);

} // namespace recon::matching

#endif // MATCHING_COST_VOLUME_H
