#ifndef SLAM_KEYFRAME_MANAGER_H
#define SLAM_KEYFRAME_MANAGER_H

#include "../core/math.h"
#include <vector>
#include <memory>
#include <mutex>
#include <algorithm>

namespace recon::slam {

struct KeyframeQuality {
    float tracking_quality = 1.0f; // Range [0.0, 1.0]
    int32_t num_features = 0;      // Tracked feature count
    float average_luma = 128.0f;   // Exposure balance metric
};

struct Keyframe {
    uint32_t id = 0;
    uint64_t timestamp_ns = 0;
    core::Matrix4 pose;            // Camera-to-world pose (T_w_c)
    KeyframeQuality quality;
    std::vector<uint8_t> luma_data;
    int32_t width = 0;
    int32_t height = 0;
};

struct KeyframeScore {
    uint32_t keyframe_id = 0;
    float total_score = 0.0f;
    float baseline_distance = 0.0f;
    float viewing_angle_deg = 0.0f;
    float overlap_estimate = 0.0f;
};

/**
 * KeyframeManager manages the lifecycle of tracked 3D camera keyframes.
 * It implements a robust, deterministic geometric selection engine based on multi-view
 * translation baseline, viewing direction angular convergence, overlap estimates,
 * and visual quality metrics.
 */
class KeyframeManager {
public:
    KeyframeManager() = default;
    ~KeyframeManager() = default;

    /**
     * Append a new keyframe to the spatial repository.
     */
    void addKeyframe(const Keyframe& kf);

    /**
     * Wipe all stored keyframes to reset map context.
     */
    void clear();

    /**
     * Retrieve a copy of a keyframe by its ID.
     */
    bool getKeyframe(uint32_t id, Keyframe& out_kf) const;

    /**
     * Count of active keyframes.
     */
    size_t getCount() const;

    /**
     * Deterministically score a candidate keyframe relative to a reference keyframe.
     */
    KeyframeScore scoreKeyframe(const Keyframe& candidate, const Keyframe& reference) const;

    /**
     * Select the Top-N reference keyframes with the best visual match / parallax
     * for a hypothetical query camera pose.
     */
    std::vector<KeyframeScore> selectTopNReferences(const core::Matrix4& query_pose, size_t n) const;

private:
    mutable std::mutex mutex_;
    std::vector<Keyframe> keyframes_;
    uint32_t next_kf_id_ = 0;
};

} // namespace recon::slam

#endif // SLAM_KEYFRAME_MANAGER_H
