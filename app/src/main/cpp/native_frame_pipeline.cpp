#include "native_frame_pipeline.h"
#include <android/log.h>
#include <algorithm>

#define LOG_TAG "NativeFramePipeline"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

NativeFramePipeline& NativeFramePipeline::getInstance() {
    static NativeFramePipeline instance;
    return instance;
}

float NativeFramePipeline::processFrame(const NativeFrame& frame) {
    if (frame.luma_data == nullptr || frame.luma_size == 0) {
        LOGE("Invalid frame received: luma_data is null or size is zero.");
        return -1.0f;
    }

    if (frame.width <= 0 || frame.height <= 0 || frame.row_stride < frame.width) {
        LOGE("Invalid frame dimensions: width=%d, height=%d, row_stride=%d", 
             frame.width, frame.height, frame.row_stride);
        return -1.0f;
    }

    // Safely calculate average luma, respecting row strides.
    // Row stride specifies the byte offset between the start of consecutive lines.
    uint64_t sum = 0;
    int32_t pixels_counted = 0;

    for (int32_t y = 0; y < frame.height; ++y) {
        const uint8_t* row_start = frame.luma_data + (y * frame.row_stride);
        
        // Ensure we don't read past the buffer bounds
        if ((size_t)(y * frame.row_stride + frame.width) > frame.luma_size) {
            LOGE("Buffer overflow risk: reading past luma_size.");
            break;
        }

        for (int32_t x = 0; x < frame.width; ++x) {
            sum += row_start[x];
            pixels_counted++;
        }
    }

    float avg_luma = 0.0f;
    if (pixels_counted > 0) {
        avg_luma = static_cast<float>(sum) / pixels_counted;
    }

    LOGI("Processed Frame: w=%d, h=%d, stride=%d, ts_ns=%lld, rot=%d, avg_luma=%.2f",
         frame.width, frame.height, frame.row_stride, 
         (long long)frame.timestamp_ns, frame.rotation_degrees, avg_luma);

    return avg_luma;
}
