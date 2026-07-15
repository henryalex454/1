#ifndef NATIVE_FRAME_H
#define NATIVE_FRAME_H

#include <stdint.h>
#include <stddef.h>

/**
 * Camera intrinsics for projective geometry cost volumes and TSDF projection.
 */
struct CameraIntrinsics {
    float fx = 0.0f;
    float fy = 0.0f;
    float cx = 0.0f;
    float cy = 0.0f;
    float d1 = 0.0f; // Radial distortion coefficient 1
    float d2 = 0.0f; // Radial distortion coefficient 2
};

/**
 * Represents a single grayscale (Luma Y-plane) frame.
 * 
 * BUFFER OWNERSHIP AND LIFECYCLE:
 * - This struct is a wrapper/view. It does NOT own the underlying `luma_data` buffer memory.
 * - The buffer is owned by the Android CameraX system (ImageProxy / ImageReader).
 * - The buffer is guaranteed to remain valid ONLY during the synchronous JNI call within 
 *   the `ImageAnalysis.Analyzer.analyze` callback scope.
 * - Downstream native modules must process this frame synchronously within that call, 
 *   or explicitly copy the `luma_data` content to a persistent buffer (e.g. in a frame pool) 
 *   if asynchronous processing is needed.
 */
struct NativeFrame {
    int32_t width = 0;
    int32_t height = 0;
    int32_t row_stride = 0;
    int64_t timestamp_ns = 0;
    int32_t rotation_degrees = 0;
    
    // Pointer to the luma (Y-plane) buffer (zero-copy view from Android memory)
    const uint8_t* luma_data = nullptr;
    size_t luma_size = 0;
    
    CameraIntrinsics intrinsics;
};

#endif // NATIVE_FRAME_H
