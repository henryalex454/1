cmake_minimum_required(VERSION 3.22.1)

project(native_recon_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Android libraries needed by our engine when building for Android.
find_library(log-lib log)
find_library(android-lib android)

# Define native sources for the Android shared library
set(NATIVE_SOURCES
    native_recon.cpp
    native_frame_pipeline.cpp
    jni_camera_bridge.cpp
    core/logging.cpp
    core/thread_pool.cpp
    core/memory_pool.cpp
    core/native_tests.cpp
    slam/orb_slam3_adapter.cpp
    slam/keyframe_manager.cpp
    matching/census.cpp
    matching/cost_volume.cpp
    matching/sgm.cpp
    volume/tsdf.cpp
    mesh/marching_cubes.cpp
)

# Host-testable subset that exercises the TSDF and marching-cubes path without JNI/Android runtime deps.
set(HOST_TEST_SOURCES
    core/native_test_runner.cpp
    core/logging.cpp
    core/thread_pool.cpp
    core/memory_pool.cpp
    core/native_tests.cpp
    volume/tsdf.cpp
    mesh/marching_cubes.cpp
)

# Build the native reconstruction shared library
add_library(native_recon_engine SHARED
    ${NATIVE_SOURCES}
)

# Specify include directories
target_include_directories(native_recon_engine PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Link Android-specific libraries when available. Host builds should still compile.
if(log-lib)
    target_link_libraries(native_recon_engine ${log-lib})
endif()
if(android-lib)
    target_link_libraries(native_recon_engine ${android-lib})
endif()

add_executable(native_test_runner
    ${HOST_TEST_SOURCES}
)

target_include_directories(native_test_runner PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

if(log-lib)
    target_link_libraries(native_test_runner ${log-lib})
endif()
if(android-lib)
    target_link_libraries(native_test_runner ${android-lib})
endif()
