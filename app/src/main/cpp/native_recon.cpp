#include <jni.h>
#include <string>
#include <android/log.h>
#include <concepts>

#define LOG_TAG "NativeReconEngine"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

// C++20 concepts check to guarantee compiler capability
template<typename T>
concept Numerical = std::integral<T> || std::floating_point<T>;

template<Numerical T>
T add_numbers(T a, T b) {
    return a + b;
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_cv_NativeRecon_getEngineVersion(JNIEnv* env, jobject /* this */) {
    int sum = add_numbers(10, 20); // C++20 concept call
    std::string version = "NativeRecon C++20 Engine v0.1.0 (C++20 Check: " + std::to_string(sum) + ")";
    LOGI("Native engine version requested: %s", version.c_str());
    return env->NewStringUTF(version.c_str());
}
