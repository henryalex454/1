#include "keyframe_manager.h"
#include "../core/logging.h"
#include <cmath>
#include <algorithm>

namespace recon::slam {

constexpr float PI = 3.1415926535f;

void KeyframeManager::addKeyframe(const Keyframe& kf) {
    std::lock_guard<std::mutex> lock(mutex_);
    Keyframe local_kf = kf;
    
    // Assign incremental ID if not set
    if (local_kf.id == 0) {
        local_kf.id = ++next_kf_id_;
    } else if (local_kf.id > next_kf_id_) {
        next_kf_id_ = local_kf.id;
    }
    
    keyframes_.push_back(local_kf);
    RECON_LOGI("KeyframeManager", "Keyframe added successfully: ID=%u, TS=%llu, Pos=[X=%.3f, Y=%.3f, Z=%.3f]",
               local_kf.id, (unsigned long long)local_kf.timestamp_ns,
               local_kf.pose(0, 3), local_kf.pose(1, 3), local_kf.pose(2, 3));
}

void KeyframeManager::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    keyframes_.clear();
    next_kf_id_ = 0;
    RECON_LOGI("KeyframeManager", "Keyframe repository cleared.");
}

bool KeyframeManager::getKeyframe(uint32_t id, Keyframe& out_kf) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = std::find_if(keyframes_.begin(), keyframes_.end(), [id](const Keyframe& k) {
        return k.id == id;
    });
    if (it != keyframes_.end()) {
        out_kf = *it;
        return true;
    }
    return false;
}

size_t KeyframeManager::getCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return keyframes_.size();
}

KeyframeScore KeyframeManager::scoreKeyframe(const Keyframe& candidate, const Keyframe& reference) const {
    KeyframeScore res;
    res.keyframe_id = candidate.id;

    // Optical centers of camera in world space (4th column of camera-to-world pose Matrix4)
    core::Vector3 C_cand(candidate.pose(0, 3), candidate.pose(1, 3), candidate.pose(2, 3));
    core::Vector3 C_ref(reference.pose(0, 3), reference.pose(1, 3), reference.pose(2, 3));

    // Baseline distance between cameras
    float B = (C_cand - C_ref).length();
    res.baseline_distance = B;

    // Camera forward viewing directions in world space (3rd column of camera-to-world Matrix4)
    core::Vector3 v_cand(candidate.pose(0, 2), candidate.pose(1, 2), candidate.pose(2, 2));
    core::Vector3 v_ref(reference.pose(0, 2), reference.pose(1, 2), reference.pose(2, 2));

    v_cand = v_cand.normalized();
    v_ref = v_ref.normalized();

    // Dot product of viewing directions
    float d = v_cand.dot(v_ref);
    float angle_rad = std::acos(std::clamp(d, -1.0f, 1.0f));
    float angle_deg = angle_rad * 180.0f / PI;
    res.viewing_angle_deg = angle_deg;

    // 1. Baseline scoring curve (Parallax vs Triangulation stability)
    // Avoid near-zero baseline since reconstruction has infinite depth uncertainty.
    float s_baseline = 0.0f;
    if (B < 0.05f) {
        s_baseline = 0.0f;
    } else if (B < 0.3f) {
        s_baseline = (B - 0.05f) / 0.25f; // Linearly scale up
    } else if (B <= 1.5f) {
        s_baseline = 1.0f;               // Ideal triangulation zone
    } else {
        s_baseline = std::exp(-0.5f * (B - 1.5f)); // Exponential degradation due to low feature overlaps
    }

    // 2. Viewing direction angle scoring curve
    // Ideal overlap occurs when cameras are parallel. Large angles reduce matching consistency.
    float s_angle = 0.0f;
    if (d > 0.0f) {
        s_angle = d; // Linear scaling: 1.0 at 0 deg, down to 0.0 at 90 deg
    }

    // 3. Frustum visual overlap proxy at target depth (modeled at 2.0 meters typical distance)
    float overlap = 1.0f - (B / 3.0f);
    if (overlap < 0.0f) overlap = 0.0f;
    res.overlap_estimate = overlap * s_angle;

    // Combine terms with tracking quality
    float tracking_quality = candidate.quality.tracking_quality;
    res.total_score = s_baseline * s_angle * res.overlap_estimate * tracking_quality;

    return res;
}

std::vector<KeyframeScore> KeyframeManager::selectTopNReferences(const core::Matrix4& query_pose, size_t n) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Construct a temporary dummy keyframe representing the query pose
    Keyframe query_kf;
    query_kf.id = 0;
    query_kf.pose = query_pose;
    
    std::vector<KeyframeScore> raw_scores;
    raw_scores.reserve(keyframes_.size());
    
    for (const auto& kf : keyframes_) {
        raw_scores.push_back(scoreKeyframe(kf, query_kf));
    }
    
    // Sort scores in descending order of total_score
    std::sort(raw_scores.begin(), raw_scores.end(), [](const KeyframeScore& a, const KeyframeScore& b) {
        return a.total_score > b.total_score;
    });
    
    // Slice to Top-N
    if (raw_scores.size() > n) {
        raw_scores.resize(n);
    }
    
    return raw_scores;
}

} // namespace recon::slam
