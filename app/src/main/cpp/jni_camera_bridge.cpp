#include <jni.h>
#include "native_frame.h"
#include "native_frame_pipeline.h"
#include "core/native_tests.h"

extern "C" {

JNIEXPORT jstring JNICALL
Java_com_example_cv_NativeRecon_runNativeTests(
    JNIEnv* env,
    jobject /* this */
) {
    std::string report = recon::core::runAllNativeTests();
    return env->NewStringUTF(report.c_str());
}

JNIEXPORT jfloat JNICALL
Java_com_example_cv_NativeRecon_processFrame(
    JNIEnv* env,
    jobject /* this */,
    jobject luma_buffer,
    jint luma_size,
    jint width,
    jint height,
    jint row_stride,
    jlong timestamp_ns,
    jint rotation_degrees,
    jfloat fx,
    jfloat fy,
    jfloat cx,
    jfloat cy
) {
    if (luma_buffer == nullptr) {
        return -1.0f;
    }

    // Direct access to the DirectByteBuffer (zero-copy)
    const uint8_t* luma_data = static_cast<const uint8_t*>(env->GetDirectBufferAddress(luma_buffer));
    if (luma_data == nullptr) {
        return -2.0f; // Indicates direct buffer access is not available or failed
    }

    // Construct the NativeFrame struct (scoped within the JNI call)
    NativeFrame frame;
    frame.width = width;
    frame.height = height;
    frame.row_stride = row_stride;
    frame.timestamp_ns = timestamp_ns;
    frame.rotation_degrees = rotation_degrees;
    frame.luma_data = luma_data;
    frame.luma_size = static_cast<size_t>(luma_size);
    
    frame.intrinsics.fx = fx;
    frame.intrinsics.fy = fy;
    frame.intrinsics.cx = cx;
    frame.intrinsics.cy = cy;

    // Process the frame in C++
    return NativeFramePipeline::getInstance().processFrame(frame);
}

}
