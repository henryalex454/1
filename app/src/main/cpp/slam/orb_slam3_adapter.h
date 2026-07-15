#ifndef SLAM_ORB_SLAM3_ADAPTER_H
#define SLAM_ORB_SLAM3_ADAPTER_H

#include "../native_frame.h"
#include "../core/math.h"
#include "../core/logging.h"
#include "../core/memory_pool.h"
#include <string>
#include <vector>
#include <mutex>
#include <memory>

// Real ORB-SLAM3 compilation hook.
// In production builds linking against full libORB_SLAM3.so, we define -DUSE_REAL_ORB_SLAM3.
#ifdef USE_REAL_ORB_SLAM3
#include <System.h>
#include <Frame.h>
#endif

namespace recon::slam {

enum class TrackingState {
    SYSTEM_NOT_READY = 0,
    INITIALIZING = 1,
    TRACKING_OK = 2,
    TRACKING_LOST = 3
};

struct MapPoint {
    uint32_t id = 0;
    core::Vector3 world_pos;
    bool is_keypoint = true;
};

struct SlamMetrics {
    TrackingState state = TrackingState::SYSTEM_NOT_READY;
    int32_t num_features_tracked = 0;
    int32_t num_keyframes = 0;
    int32_t num_map_points = 0;
    float tracking_latency_ms = 0.0f;
    uint64_t last_processed_timestamp_ns = 0;
};

/**
 * High-Fidelity Monocular ORB-SLAM3 Integration Adapter.
 * 
 * COORDINATE SYSTEM CONVENTIONS:
 * - Camera Space (OpenCV standard):
 *   - Origin: Camera optical center
 *   - X-axis: Points right (image coordinate width direction)
 *   - Y-axis: Points down (image coordinate height direction)
 *   - Z-axis: Points forward (optical view axis / depth)
 * 
 * - World Space (Standard SLAM reference):
 *   - Origin: Initial camera optical center at start ($T_{w,c0} = I$)
 *   - Z-axis: Orthogonal to ground plane (or initialized vertical line of gravity)
 * 
 * - Transformation Poses:
 *   - Returns $T_{c,w}$ (World-to-Camera transform) or $T_{w,c}$ (Camera-to-World pose).
 *   - Poses are represented as 4x4 homogenous matrices (Matrix4).
 */
class OrbSlam3Adapter {
public:
    explicit OrbSlam3Adapter(std::shared_ptr<core::BufferPool> buffer_pool = nullptr);
    ~OrbSlam3Adapter();

    /**
     * Initialize ORB-SLAM3 engine with calibration settings.
     * @param vocab_file_path Path to the ORB vocabulary database (ORBvoc.txt)
     * @param settings_file_path Path to the camera calibration .yaml configurations
     */
    bool initialize(const std::string& vocab_file_path, const std::string& settings_file_path);

    /**
     * Inject a single CameraX luma frame and perform monocular tracking.
     * Returns 4x4 homogeneous Camera-to-World transform ($T_{w,c}$).
     */
    core::Matrix4 processFrame(const NativeFrame& frame);

    /**
     * Get active real-time diagnostics metrics of the tracking thread.
     */
    SlamMetrics getMetrics() const;

    /**
     * Get active map points for 3D visualization.
     */
    std::vector<MapPoint> getActiveMapPoints() const;

    /**
     * Reset the map and force-restart monocular tracking.
     */
    void reset();

    /**
     * Gracefully terminate tracking pipelines.
     */
    void shutdown();

private:
    // Core state and threading protection
    mutable std::mutex mutex_;
    bool is_initialized_ = false;
    TrackingState state_ = TrackingState::SYSTEM_NOT_READY;
    
    // Memory pooling for frame caching
    std::shared_ptr<core::BufferPool> buffer_pool_;
    
    // SLAM Statistics
    std::vector<MapPoint> map_points_;
    int32_t num_keyframes_ = 0;
    core::Matrix4 current_pose_; // Camera-to-World ($T_{w,c}$)
    uint64_t last_timestamp_ns_ = 0;

    // Last frame tracking memory (for optical flow / motion simulation in testing)
    core::Vector3 last_grad_motion_;
    float simulated_angle_ = 0.0f;

#ifdef USE_REAL_ORB_SLAM3
    // Real ORB-SLAM3 Core object pointer
    std::unique_ptr<ORB_SLAM3::System> slam_system_;
#endif
};

} // namespace recon::slam

#endif // SLAM_ORB_SLAM3_ADAPTER_H
