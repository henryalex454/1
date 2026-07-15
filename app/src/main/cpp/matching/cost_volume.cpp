#include "cost_volume.h"
#include <cmath>
#include <cstring>
#include <algorithm>

namespace recon::matching {

void CostVolume::resize(const CostVolumeConfig& cfg, std::shared_ptr<recon::core::BufferPool> pool) {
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

bool build_cost_volume_scalar(
    const MultiViewContext& ctx,
    const CostVolumeConfig& cfg,
    CensusWindowSize window_size,
    CostVolume& out_volume,
    std::shared_ptr<recon::core::BufferPool> pool
) {
    // 1. Validate inputs
    if (cfg.width <= 0 || cfg.height <= 0 || cfg.num_depth_levels <= 0) {
        return false;
    }
    if (cfg.min_inverse_depth < 0.0f || cfg.max_inverse_depth < cfg.min_inverse_depth) {
        return false;
    }
    if (!ctx.reference_frame.luma_data) {
        return false;
    }

    // 2. Allocate CostVolume memory
    out_volume.resize(cfg, pool);

    const float penalty = (window_size == CensusWindowSize::WINDOW_3x3) ? 8.0f : 24.0f;

    // Handle corner case: no source frames
    if (ctx.source_frames.empty()) {
        size_t total_elements = static_cast<size_t>(cfg.width) * cfg.height * cfg.num_depth_levels;
        for (size_t i = 0; i < total_elements; ++i) {
            out_volume.data[i] = penalty;
        }
        return true;
    }

    // 3. Pre-compute Census Descriptors for reference frame
    CensusDescriptorBuffer ref_census;
    if (!compute_census_neon(ctx.reference_frame, window_size, ref_census)) {
        return false;
    }

    // 4. Pre-compute Census Descriptors for all source frames
    std::vector<CensusDescriptorBuffer> source_censuses(ctx.source_frames.size());
    for (size_t i = 0; i < ctx.source_frames.size(); ++i) {
        if (!compute_census_neon(ctx.source_frames[i], window_size, source_censuses[i])) {
            return false;
        }
    }

    // 5. Pre-compute Relative Rigid Transformations: T_src_ref = T_w_src^-1 * T_w_ref
    // P_src = T_src_ref * P_ref
    std::vector<recon::core::Matrix4> T_src_ref_list(ctx.source_frames.size());
    for (size_t i = 0; i < ctx.source_frames.size(); ++i) {
        recon::core::Matrix4 T_src_w = ctx.source_poses[i].inverseRigid();
        T_src_ref_list[i] = T_src_w * ctx.reference_pose;
    }

    // Reference Camera Intrinsics
    float fx = ctx.reference_frame.intrinsics.fx;
    float fy = ctx.reference_frame.intrinsics.fy;
    float cx = ctx.reference_frame.intrinsics.cx;
    float cy = ctx.reference_frame.intrinsics.cy;
    if (fx <= 0.0f) fx = static_cast<float>(cfg.width);
    if (fy <= 0.0f) fy = static_cast<float>(cfg.height);
    if (cx <= 0.0f) cx = cfg.width / 2.0f;
    if (cy <= 0.0f) cy = cfg.height / 2.0f;

    // 6. Build the Cost Volume
    for (int32_t y = 0; y < cfg.height; ++y) {
        for (int32_t x = 0; x < cfg.width; ++x) {
            for (int32_t d = 0; d < cfg.num_depth_levels; ++d) {
                // Compute inverse depth and depth Z
                float inv_depth;
                if (cfg.num_depth_levels > 1) {
                    inv_depth = cfg.min_inverse_depth + d * (cfg.max_inverse_depth - cfg.min_inverse_depth) / (cfg.num_depth_levels - 1);
                } else {
                    inv_depth = cfg.min_inverse_depth;
                }

                float z = (inv_depth > 1e-5f) ? (1.0f / inv_depth) : 1e5f;

                // Back-project reference pixel (x, y) at depth z to 3D point in reference camera space
                recon::core::Vector3 P_ref = recon::core::reproject(
                    static_cast<float>(x), static_cast<float>(y), z,
                    fx, fy, cx, cy
                );

                float total_cost = 0.0f;

                // Accumulate costs from all source views
                for (size_t i = 0; i < ctx.source_frames.size(); ++i) {
                    const auto& src_frame = ctx.source_frames[i];
                    
                    // Transform point to source camera space
                    recon::core::Vector3 P_src = T_src_ref_list[i].transformPoint(P_ref);

                    // Project point onto source image plane
                    float fx_src = src_frame.intrinsics.fx;
                    float fy_src = src_frame.intrinsics.fy;
                    float cx_src = src_frame.intrinsics.cx;
                    float cy_src = src_frame.intrinsics.cy;
                    if (fx_src <= 0.0f) fx_src = static_cast<float>(src_frame.width);
                    if (fy_src <= 0.0f) fy_src = static_cast<float>(src_frame.height);
                    if (cx_src <= 0.0f) cx_src = src_frame.width / 2.0f;
                    if (cy_src <= 0.0f) cy_src = src_frame.height / 2.0f;

                    float u_src = 0.0f, v_src = 0.0f;
                    bool projected = recon::core::project(P_src, fx_src, fy_src, cx_src, cy_src, u_src, v_src);

                    if (projected) {
                        int32_t px = static_cast<int32_t>(std::round(u_src));
                        int32_t py = static_cast<int32_t>(std::round(v_src));

                        if (px >= 0 && px < src_frame.width && py >= 0 && py < src_frame.height) {
                            // Extract Census descriptors
                            uint32_t ref_desc = ref_census.descriptors[y * ctx.reference_frame.width + x];
                            uint32_t src_desc = source_censuses[i].descriptors[py * src_frame.width + px];

                            // Add Hamming distance
                            total_cost += static_cast<float>(hamming_distance(ref_desc, src_desc));
                        } else {
                            total_cost += penalty; // Out of bounds penalty
                        }
                    } else {
                        total_cost += penalty; // Behind camera penalty
                    }
                }

                // Average cost across all source views
                float avg_cost = total_cost / static_cast<float>(ctx.source_frames.size());
                out_volume.set_cost(x, y, d, avg_cost);
            }
        }
    }

    return true;
}

} // namespace recon::matching
