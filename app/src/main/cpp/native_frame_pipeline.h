#ifndef NATIVE_FRAME_PIPELINE_H
#define NATIVE_FRAME_PIPELINE_H

#include "native_frame.h"

class NativeFramePipeline {
public:
    static NativeFramePipeline& getInstance();

    // Process a received camera frame.
    // Returns average luma value on success, or -1.0f on error.
    float processFrame(const NativeFrame& frame);

private:
    NativeFramePipeline() = default;
    ~NativeFramePipeline() = default;
    NativeFramePipeline(const NativeFramePipeline&) = delete;
    NativeFramePipeline& operator=(const NativeFramePipeline&) = delete;
};

#endif // NATIVE_FRAME_PIPELINE_H
