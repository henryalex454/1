#include "sgm.h"
#include <cmath>
#include <cstring>
#include <algorithm>
#include <limits>

namespace recon::matching {

void SgmVolume::resize(const SgmConfig& cfg, std::shared_ptr<recon::core::BufferPool> pool) {
    config = cfg;
    size_t num_elements = static_cast<size_t>(cfg.width) * cfg.height * cfg.num_depth_levels;
    size_t bytes = num_elements * sizeof(float);

    if (pool) {
        pooled_storage = pool->acquire(bytes);
        vector_storage.clear();
        data = reinterpret_cast<float*>(pooled_storage.data());
    } else {
        pooled_storage.release();
        vector_storage.assign(num_elements, 0.0f);
        data = vector_storage.data();
    }
}

// Struct to represent a direction of SGM accumulation
struct SgmDirection {
    int dx;
    int dy;
    // Parameters to control the sweep loops
    int x_start;
    int x_end;
    int x_step;
    int y_start;
    int y_end;
    int y_step;
};

bool run_sgm_aggregation(
    const CostVolume& base_volume,
    const SgmConfig& config,
    SgmVolume& out_sgm_volume,
    std::shared_ptr<recon::core::BufferPool> pool
) {
    const int32_t W = config.width;
    const int32_t H = config.height;
    const int32_t D = config.num_depth_levels;

    if (W <= 0 || H <= 0 || D <= 0 || !base_volume.data) {
        return false;
    }

    // 1. Initialize output SgmVolume to 0
    out_sgm_volume.resize(config, pool);
    size_t total_elements = static_cast<size_t>(W) * H * D;
    std::memset(out_sgm_volume.data, 0, total_elements * sizeof(float));

    // 2. Allocate a temporary buffer for L_r calculation (recycled from pool)
    recon::core::PooledBuffer L_temp_pooled;
    std::vector<float> L_temp_vector;
    float* L_temp_data = nullptr;

    if (pool) {
        L_temp_pooled = pool->acquire(total_elements * sizeof(float));
        L_temp_data = reinterpret_cast<float*>(L_temp_pooled.data());
    } else {
        L_temp_vector.assign(total_elements, 0.0f);
        L_temp_data = L_temp_vector.data();
    }

    // Define 8 directions with their respective correct sweep loops
    const SgmDirection directions[8] = {
        // 1. Left -> Right
        {1, 0, 0, W, 1, 0, H, 1},
        // 2. Right -> Left
        {-1, 0, W - 1, -1, -1, 0, H, 1},
        // 3. Top -> Bottom
        {0, 1, 0, W, 1, 0, H, 1},
        // 4. Bottom -> Top
        {0, -1, 0, W, 1, H - 1, -1, -1},
        // 5. Top-Left -> Bottom-Right
        {1, 1, 0, W, 1, 0, H, 1},
        // 6. Top-Right -> Bottom-Left
        {-1, 1, W - 1, -1, -1, 0, H, 1},
        // 7. Bottom-Left -> Top-Right
        {1, -1, 0, W, 1, H - 1, -1, -1},
        // 8. Bottom-Right -> Top-Left
        {-1, -1, W - 1, -1, -1, H - 1, -1, -1}
    };

    // 3. Process each direction
    for (int dir_idx = 0; dir_idx < 8; ++dir_idx) {
        const auto& dir = directions[dir_idx];

        for (int y = dir.y_start; y != dir.y_end; y += dir.y_step) {
            for (int x = dir.x_start; x != dir.x_end; x += dir.x_step) {
                
                int prev_x = x - dir.dx;
                int prev_y = y - dir.dy;

                size_t curr_pixel_offset = (static_cast<size_t>(y) * W + x) * D;

                if (prev_x >= 0 && prev_x < W && prev_y >= 0 && prev_y < H) {
                    // Pixel p-r is inside bounds. Run the full recurrence:
                    size_t prev_pixel_offset = (static_cast<size_t>(prev_y) * W + prev_x) * D;

                    // Find minimum value in prev_pixel L_r costs
                    float min_prev_L = std::numeric_limits<float>::max();
                    for (int d = 0; d < D; ++d) {
                        float val = L_temp_data[prev_pixel_offset + d];
                        if (val < min_prev_L) {
                            min_prev_L = val;
                        }
                    }

                    for (int d = 0; d < D; ++d) {
                        float v0 = L_temp_data[prev_pixel_offset + d];
                        float v1 = (d > 0) ? (L_temp_data[prev_pixel_offset + d - 1] + config.P1) : std::numeric_limits<float>::max();
                        float v2 = (d < D - 1) ? (L_temp_data[prev_pixel_offset + d + 1] + config.P1) : std::numeric_limits<float>::max();
                        float v3 = min_prev_L + config.P2;

                        float min_term = std::min({v0, v1, v2, v3});
                        float base_cost = base_volume.get_cost(x, y, d);

                        float L_r_val = base_cost + min_term - min_prev_L;
                        L_temp_data[curr_pixel_offset + d] = L_r_val;

                        // Accumulate to aggregate volume
                        out_sgm_volume.data[curr_pixel_offset + d] += L_r_val;
                    }
                } else {
                    // Boundary condition: L_r(p, d) = C(p, d)
                    for (int d = 0; d < D; ++d) {
                        float base_cost = base_volume.get_cost(x, y, d);
                        L_temp_data[curr_pixel_offset + d] = base_cost;
                        out_sgm_volume.data[curr_pixel_offset + d] += base_cost;
                    }
                }
            }
        }
    }

    return true;
}

bool compute_disparity_map(
    const SgmVolume& sgm_volume,
    DisparityMap& out_disparity_map
) {
    const int32_t W = sgm_volume.config.width;
    const int32_t H = sgm_volume.config.height;
    const int32_t D = sgm_volume.config.num_depth_levels;

    if (W <= 0 || H <= 0 || D <= 0 || !sgm_volume.data) {
        return false;
    }

    out_disparity_map.width = W;
    out_disparity_map.height = H;
    out_disparity_map.disparities.assign(W * H, 0.0f);

    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            int32_t best_d = 0;
            float min_cost = std::numeric_limits<float>::max();

            // Winner-Take-All selection
            for (int d = 0; d < D; ++d) {
                float cost = sgm_volume.get_cost(x, y, d);
                if (cost < min_cost) {
                    min_cost = cost;
                    best_d = d;
                }
            }

            float refined_d = static_cast<float>(best_d);

            // Subpixel refinement using quadratic fitting (only where valid)
            if (sgm_volume.config.enable_subpixel && best_d > 0 && best_d < D - 1) {
                float c_minus = sgm_volume.get_cost(x, y, best_d - 1);
                float c_zero = min_cost;
                float c_plus = sgm_volume.get_cost(x, y, best_d + 1);

                float denom = c_minus + c_plus - 2.0f * c_zero;
                if (denom > 1e-4f) {
                    refined_d = static_cast<float>(best_d) + 0.5f * (c_minus - c_plus) / denom;
                    // Clamp to make sure refinement stays in local neighborhood bounds
                    refined_d = std::clamp(refined_d, static_cast<float>(best_d - 1), static_cast<float>(best_d + 1));
                }
            }

            out_disparity_map.disparities[y * W + x] = refined_d;
        }
    }

    return true;
}

} // namespace recon::matching
