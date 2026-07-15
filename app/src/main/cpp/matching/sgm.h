#ifndef MATCHING_SGM_H
#define MATCHING_SGM_H

#include "cost_volume.h"
#include "../core/memory_pool.h"
#include <vector>
#include <memory>

namespace recon::matching {

struct SgmConfig {
    int32_t width = 0;
    int32_t height = 0;
    int32_t num_depth_levels = 0;
    float P1 = 2.0f; // Penalty for small disparity change (+-1)
    float P2 = 8.0f; // Penalty for larger disparity changes
    bool enable_subpixel = true;
};

struct SgmVolume {
    SgmConfig config;
    recon::core::PooledBuffer pooled_storage;
    std::vector<float> vector_storage;
    float* data = nullptr; // Pointer to aggregated costs (x, y, d)

    void resize(const SgmConfig& cfg, std::shared_ptr<recon::core::BufferPool> pool = nullptr);

    inline float get_cost(int32_t x, int32_t y, int32_t d) const {
        if (!data || x < 0 || x >= config.width || y < 0 || y >= config.height || d < 0 || d >= config.num_depth_levels) {
            return 1e6f;
        }
        return data[(y * config.width + x) * config.num_depth_levels + d];
    }

    inline void set_cost(int32_t x, int32_t y, int32_t d, float val) {
        if (data && x >= 0 && x < config.width && y >= 0 && y < config.height && d >= 0 && d < config.num_depth_levels) {
            data[(y * config.width + x) * config.num_depth_levels + d] = val;
        }
    }
};

struct DisparityMap {
    int32_t width = 0;
    int32_t height = 0;
    std::vector<float> disparities; // WTA depth/disparity index, subpixel-refined if enabled
};

/**
 * Runs 8-direction Semi-Global Matching (SGM) over a base CostVolume.
 * Stores result in out_sgm_volume. Uses BufferPool to recycle intermediate buffers.
 */
bool run_sgm_aggregation(
    const CostVolume& base_volume,
    const SgmConfig& config,
    SgmVolume& out_sgm_volume,
    std::shared_ptr<recon::core::BufferPool> pool = nullptr
);

/**
 * Extracts a dense disparity/inverse-depth map from the SgmVolume using Winner-Take-All selection
 * and optional subpixel quadratic refinement.
 */
bool compute_disparity_map(
    const SgmVolume& sgm_volume,
    DisparityMap& out_disparity_map
);

} // namespace recon::matching

#endif // MATCHING_SGM_H
