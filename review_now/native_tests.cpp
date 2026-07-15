#include "native_tests.h"
#include "math.h"
#include "logging.h"
#include "thread_pool.h"
#include "memory_pool.h"
#include "../volume/tsdf.h"
#include "../mesh/marching_cubes.h"
#include <sstream>
#include <atomic>
#include <chrono>
#include <iostream>
#include <limits>

namespace recon::core {

// A local structure to collect test failure messages without crashing the JVM or native runtime
struct TestFailureException {
    std::string message;
    std::string file;
    int line;
};

std::string runAllNativeTests() {
    std::stringstream report;
    int tests_run = 0;
    int tests_failed = 0;

    // Override the fatal assertion failure handler for testing
    auto previous_handler = g_assertion_failure_handler;
    g_assertion_failure_handler = [](const char* msg, const char* file, int line) {
        throw TestFailureException{msg, file, line};
    };

    auto run_test = [&](const std::string& name, auto test_func) {
        std::cout << "[RUN] " << name << std::endl;
        tests_run++;
        try {
            test_func();
            std::cout << "[DONE] " << name << std::endl;
            report << "[PASS] " << name << "\n";
        } catch (const TestFailureException& e) {
            tests_failed++;
            report << "[FAIL] " << name << " -> Assertion failed: " << e.message 
                   << " at " << e.file << ":" << e.line << "\n";
        } catch (const std::exception& e) {
            tests_failed++;
            report << "[FAIL] " << name << " -> Unhandled exception: " << e.what() << "\n";
        } catch (...) {
            tests_failed++;
            report << "[FAIL] " << name << " -> Unknown exception thrown.\n";
        }
    };

    run_test("Tsdf_Fronto_Parallel_Plane_Zero_Crossing", []() {
        using namespace recon::core;
        using namespace recon::volume;

        TsdfConfig cfg;
        cfg.voxel_size_m = 0.01f;
        cfg.truncation_distance_m = 0.04f;
        cfg.max_weight = 4.0f;
        cfg.max_blocks = 4096;
        cfg.bucket_count = 256;
        cfg.voxel_extent = 256;

        TsdfVolume volume(cfg);

        DepthMap depth;
        depth.width = 16;
        depth.height = 16;
        depth.is_inverse_depth = false;
        depth.values.assign(depth.width * depth.height, 1.0f);

        CameraIntrinsics intrinsics;
        intrinsics.fx = 500.0f;
        intrinsics.fy = 500.0f;
        intrinsics.cx = 8.0f;
        intrinsics.cy = 8.0f;

        CameraPose pose = Matrix4::identity();

        bool ok = integrate_depth_map(depth, pose, intrinsics, volume);
        RECON_ASSERT(ok, "TSDF", "Depth integration should succeed");

        int32_t plane_z_index = static_cast<int32_t>(std::round(1.0f / cfg.voxel_size_m));
        TsdfVoxel* voxel = volume.getVoxel(0, 0, plane_z_index);
        RECON_ASSERT(voxel != nullptr, "TSDF", "Expected voxel near fronto-parallel plane to be created");
        RECON_ASSERT(std::abs(voxel->tsdf) < 1e-4f, "TSDF", "TSDF value should cross zero at the plane depth");
        RECON_ASSERT(voxel->weight >= 1.0f, "TSDF", "Weight should increase after fusion");

        for (int i = 0; i < 3; ++i) {
            ok = integrate_depth_map(depth, pose, intrinsics, volume);
            RECON_ASSERT(ok, "TSDF", "Repeated depth integration should succeed");
        }

        voxel = volume.getVoxel(0, 0, plane_z_index);
        RECON_ASSERT(voxel != nullptr, "TSDF", "Voxel should remain accessible after repeated fusion");
        RECON_ASSERT(voxel->weight <= cfg.max_weight + 1e-4f, "TSDF", "Weight should be capped at maxWeight");
        RECON_ASSERT(std::abs(voxel->weight - cfg.max_weight) < 1e-4f, "TSDF", "Weight should saturate at maxWeight after repeated fusion");
    });

    run_test("Mesh_Marching_Cubes_Plane_Sphere_And_Cube_Extraction", []() {
        using namespace recon::mesh;
        using namespace recon::volume;

        TsdfConfig cfg;
        cfg.voxel_size_m = 0.01f;
        cfg.truncation_distance_m = 0.04f;
        cfg.max_weight = 4.0f;
        cfg.max_blocks = 256;
        cfg.bucket_count = 256;
        cfg.block_size = 4;
        cfg.voxel_extent = 16;

        TsdfVolume volume(cfg);
        for (int z = 0; z < static_cast<int>(cfg.block_size); ++z) {
            for (int y = 0; y < static_cast<int>(cfg.block_size); ++y) {
                for (int x = 0; x < static_cast<int>(cfg.block_size); ++x) {
                    TsdfVoxel* voxel = volume.getVoxel(x, y, z);
                    RECON_ASSERT(voxel != nullptr, "MESH", "Synthetic voxel should be created");
                    const float plane_value = (z >= 2) ? 0.5f : -0.5f;
                    voxel->tsdf = plane_value;
                    voxel->weight = 2.0f;
                }
            }
        }

        MeshSegment plane_segment;
        bool ok = extract_mesh_for_block(volume, {0, 0, 0}, plane_segment);
        RECON_ASSERT(ok, "MESH", "Plane mesh extraction should succeed");
        RECON_ASSERT(!plane_segment.vertices.empty(), "MESH", "Plane should emit vertices");
        RECON_ASSERT(!plane_segment.triangles.empty(), "MESH", "Plane should emit triangles");

        TsdfVolume sphere_volume(cfg);
        for (int z = 0; z < static_cast<int>(cfg.block_size); ++z) {
            for (int y = 0; y < static_cast<int>(cfg.block_size); ++y) {
                for (int x = 0; x < static_cast<int>(cfg.block_size); ++x) {
                    TsdfVoxel* voxel = sphere_volume.getVoxel(x, y, z);
                    RECON_ASSERT(voxel != nullptr, "MESH", "Sphere voxel should be created");
                    const float dx = static_cast<float>(x) - 1.5f;
                    const float dy = static_cast<float>(y) - 1.5f;
                    const float dz = static_cast<float>(z) - 1.5f;
                    const float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
                    voxel->tsdf = 1.0f - distance;
                    voxel->weight = 2.0f;
                }
            }
        }

        MeshSegment sphere_segment;
        ok = extract_mesh_for_block(sphere_volume, {0, 0, 0}, sphere_segment);
        RECON_ASSERT(ok, "MESH", "Sphere mesh extraction should succeed");
        RECON_ASSERT(!sphere_segment.vertices.empty(), "MESH", "Sphere should emit vertices");

        TsdfVolume cube_volume(cfg);
        for (int z = 0; z < static_cast<int>(cfg.block_size); ++z) {
            for (int y = 0; y < static_cast<int>(cfg.block_size); ++y) {
                for (int x = 0; x < static_cast<int>(cfg.block_size); ++x) {
                    TsdfVoxel* voxel = cube_volume.getVoxel(x, y, z);
                    RECON_ASSERT(voxel != nullptr, "MESH", "Cube voxel should be created");
                    const bool inside = x >= 1 && x <= 2 && y >= 1 && y <= 2 && z >= 1 && z <= 2;
                    voxel->tsdf = inside ? -0.5f : 0.5f;
                    voxel->weight = 2.0f;
                }
            }
        }

        MeshSegment cube_segment;
        ok = extract_mesh_for_block(cube_volume, {0, 0, 0}, cube_segment);
        RECON_ASSERT(ok, "MESH", "Cube mesh extraction should succeed");
        RECON_ASSERT(!cube_segment.vertices.empty(), "MESH", "Cube should emit vertices");
    });

    run_test("Mesh_Marching_Cubes_Dirty_Block_Incremental_Updates", []() {
        using namespace recon::mesh;
        using namespace recon::volume;

        TsdfConfig cfg;
        cfg.voxel_size_m = 0.01f;
        cfg.truncation_distance_m = 0.04f;
        cfg.max_weight = 4.0f;
        cfg.max_blocks = 256;
        cfg.bucket_count = 256;
        cfg.block_size = 4;
        cfg.voxel_extent = 16;

        TsdfVolume volume(cfg);
        for (int z = 0; z < static_cast<int>(cfg.block_size); ++z) {
            for (int y = 0; y < static_cast<int>(cfg.block_size); ++y) {
                for (int x = 0; x < static_cast<int>(cfg.block_size); ++x) {
                    TsdfVoxel* voxel = volume.getVoxel(x, y, z);
                    RECON_ASSERT(voxel != nullptr, "MESH", "Dirty-block voxel should be created");
                    voxel->tsdf = 0.5f;
                    voxel->weight = 2.0f;
                }
            }
        }

        MeshCache cache;
        bool ok = update_mesh_cache(volume, cache);
        RECON_ASSERT(ok, "MESH", "Initial mesh cache update should succeed");
        RECON_ASSERT(cache.segmentCount() >= 1, "MESH", "Mesh cache should contain at least one segment");

        BlockIndex changed_block{0, 0, 0};
        TsdfVoxel* changed_voxel = volume.getVoxel(0, 0, 0);
        RECON_ASSERT(changed_voxel != nullptr, "MESH", "Changed block voxel should be accessible");
        changed_voxel->tsdf = -0.5f;
        changed_voxel->weight = 2.0f;
        volume.markBlockDirty(changed_block);

        const size_t before_vertices = cache.segments.at(changed_block).vertices.size();
        const size_t before_triangles = cache.segments.at(changed_block).triangles.size();
        const uint64_t initial_revision = cache.segments.at(changed_block).source_revision;
        ok = update_mesh_cache(volume, cache);
        RECON_ASSERT(ok, "MESH", "Incremental mesh cache update should succeed");
        RECON_ASSERT(cache.segments.at(changed_block).vertices.size() > before_vertices, "MESH", "Changed block should produce new mesh geometry");
        RECON_ASSERT(cache.segments.at(changed_block).triangles.size() > before_triangles, "MESH", "Changed block should produce new mesh triangles");
        RECON_ASSERT(cache.segments.at(changed_block).source_revision > initial_revision, "MESH", "Dirty block should receive a newer mesh revision");
    });

    // Restore original assertion handler
    g_assertion_failure_handler = previous_handler;

    // Compile summary
    std::stringstream final_status;
    final_status << "NATIVE UNIT TESTS COMPLETED: Run=" << tests_run 
                 << ", Failed=" << tests_failed << "\n\n" 
                 << report.str();
    
    if (tests_failed > 0) {
        final_status << "\nSTATUS: FAILED";
    } else {
        final_status << "\nSTATUS: SUCCESS";
    }

    return final_status.str();
}

#if 0
std::string runAllNativeTestsLegacy() {
    std::stringstream report;
    int tests_run = 0;
    int tests_failed = 0;

    // Override the fatal assertion failure handler for testing
    auto previous_handler = g_assertion_failure_handler;
    g_assertion_failure_handler = [](const char* msg, const char* file, int line) {
        throw TestFailureException{msg, file, line};
    };

    auto run_test = [&](const std::string& name, auto test_func) {
        tests_run++;
        try {
            test_func();
            report << "[PASS] " << name << "\n";
        } catch (const TestFailureException& e) {
            tests_failed++;
            report << "[FAIL] " << name << " -> Assertion failed: " << e.message 
                   << " at " << e.file << ":" << e.line << "\n";
        } catch (const std::exception& e) {
            tests_failed++;
            report << "[FAIL] " << name << " -> Unhandled exception: " << e.what() << "\n";
        } catch (...) {
            tests_failed++;
            report << "[FAIL] " << name << " -> Unknown exception thrown.\n";
        }
    };

    // ==========================================
    // 1) MATH UTILITIES TESTS
    // ==========================================
    run_test("Math_Vector3_Arithmetic", []() {
        Vector3 v1(1.0f, 2.0f, 3.0f);
        Vector3 v2(4.0f, 5.0f, 6.0f);

        Vector3 sum = v1 + v2;
        RECON_ASSERT(sum == Vector3(5.0f, 7.0f, 9.0f), "TEST", "Vector addition failed");

        Vector3 diff = v2 - v1;
        RECON_ASSERT(diff == Vector3(3.0f, 3.0f, 3.0f), "TEST", "Vector subtraction failed");

        Vector3 scaled = v1 * 2.5f;
        RECON_ASSERT(scaled == Vector3(2.5f, 5.0f, 7.5f), "TEST", "Vector scalar multiplication failed");

        float dot = v1.dot(v2);
        RECON_ASSERT(std::abs(dot - 32.0f) < 1e-5f, "TEST", "Vector dot product failed");

        Vector3 cross = v1.cross(v2);
        RECON_ASSERT(cross == Vector3(-3.0f, 6.0f, -3.0f), "TEST", "Vector cross product failed");

        Vector3 v3(3.0f, 0.0f, 4.0f);
        RECON_ASSERT(std::abs(v3.length() - 5.0f) < 1e-5f, "TEST", "Vector length failed");

        Vector3 norm = v3.normalized();
        RECON_ASSERT(norm == Vector3(0.6f, 0.0f, 0.8f), "TEST", "Vector normalization failed");
    });

    run_test("Math_Matrix4_Transformations", []() {
        Matrix4 id = Matrix4::identity();
        Vector3 pt(1.0f, 2.0f, 3.0f);
        RECON_ASSERT(id.transformPoint(pt) == pt, "TEST", "Identity transform point failed");

        // Set up translation matrix (tx=5, ty=10, tz=15)
        Matrix4 translation = Matrix4::identity();
        translation(0, 3) = 5.0f;
        translation(1, 3) = 10.0f;
        translation(2, 3) = 15.0f;

        Vector3 translated = translation.transformPoint(pt);
        RECON_ASSERT(translated == Vector3(6.0f, 12.0f, 18.0f), "TEST", "Translation transform point failed");

        // Direction vector should ignore translation
        Vector3 dir(1.0f, 1.0f, 1.0f);
        Vector3 trans_dir = translation.transformDirection(dir);
        RECON_ASSERT(trans_dir == dir, "TEST", "Translation transform direction failed");

        // Test Matrix Inverse for Rigid Transforms
        Matrix4 inv_trans = translation.inverseRigid();
        Vector3 original_pt = inv_trans.transformPoint(translated);
        RECON_ASSERT(original_pt == pt, "TEST", "Matrix rigid inverse transformation failed");
    });

    run_test("Math_Camera_Projection", []() {
        float fx = 500.0f, fy = 500.0f;
        float cx = 320.0f, cy = 240.0f;
        
        Vector3 cam_pt(1.0f, 2.0f, 10.0f); // 10 meters depth
        float u = 0.0f, v = 0.0f;
        bool status = project(cam_pt, fx, fy, cx, cy, u, v);

        RECON_ASSERT(status == true, "TEST", "Camera projection failed on frontward point");
        RECON_ASSERT(std::abs(u - 370.0f) < 1e-5f, "TEST", "Projected U-coordinate mismatch");
        RECON_ASSERT(std::abs(v - 340.0f) < 1e-5f, "TEST", "Projected V-coordinate mismatch");

        // Test re-projection back to camera space
        Vector3 re_pt = reproject(u, v, 10.0f, fx, fy, cx, cy);
        RECON_ASSERT(re_pt == cam_pt, "TEST", "Camera back-projection mismatch");

        // Test behind camera rejection
        Vector3 back_pt(1.0f, 2.0f, -1.0f);
        status = project(back_pt, fx, fy, cx, cy, u, v);
        RECON_ASSERT(status == false, "TEST", "Camera projection failed to reject behind-camera coordinates");
    });

    // ==========================================
    // 2) LOGGING & ERROR HANDLING TESTS
    // ==========================================
    run_test("Logging_Result_Variant", []() {
        Result<int, ErrorCode> ok_res(42);
        RECON_ASSERT(ok_res.is_ok() == true, "TEST", "Result state failed (is_ok)");
        RECON_ASSERT(ok_res.is_err() == false, "TEST", "Result state failed (is_err)");
        RECON_ASSERT(ok_res.value() == 42, "TEST", "Result value mismatch");

        Result<int, ErrorCode> err_res(ErrorCode::INVALID_ARGUMENT);
        RECON_ASSERT(err_res.is_ok() == false, "TEST", "Result state failed (is_ok on error)");
        RECON_ASSERT(err_res.is_err() == true, "TEST", "Result state failed (is_err on error)");
        RECON_ASSERT(err_res.error() == ErrorCode::INVALID_ARGUMENT, "TEST", "Result error code mismatch");
    });

    // ==========================================
    // 3) THREAD POOL & QUEUES TESTS
    // ==========================================
    run_test("Thread_BoundedQueue_Flow", []() {
        BoundedQueue<int> queue(5);
        RECON_ASSERT(queue.size() == 0, "TEST", "Queue size initialization mismatch");

        queue.push(10);
        queue.push(20);
        RECON_ASSERT(queue.size() == 2, "TEST", "Queue size post-push mismatch");

        int val = 0;
        bool pop_status = queue.pop(val);
        RECON_ASSERT(pop_status == true, "TEST", "Queue pop failed");
        RECON_ASSERT(val == 10, "TEST", "Queue pop value order mismatch");

        pop_status = queue.try_pop(val);
        RECON_ASSERT(pop_status == true, "TEST", "Queue try_pop failed");
        RECON_ASSERT(val == 20, "TEST", "Queue try_pop value mismatch");

        pop_status = queue.try_pop(val);
        RECON_ASSERT(pop_status == false, "TEST", "Queue try_pop did not fail on empty queue");
    });

    run_test("Thread_ThreadPool_Tasks", []() {
        ThreadPool pool(2);
        std::atomic<int> counter{0};

        auto fut1 = pool.enqueue([&]() {
            counter += 10;
            return 1;
        });

        auto fut2 = pool.enqueue([&]() {
            counter += 20;
            return 2;
        });

        int res1 = fut1.get();
        int res2 = fut2.get();

        RECON_ASSERT(res1 == 1, "TEST", "ThreadPool task 1 output mismatch");
        RECON_ASSERT(res2 == 2, "TEST", "ThreadPool task 2 output mismatch");
        RECON_ASSERT(counter.load() == 30, "TEST", "ThreadPool atomic mutation failed");
    });

    // ==========================================
    // 4) MEMORY POOLS & RECYCLING TESTS
    // ==========================================
    run_test("Memory_BufferPool_Caching", []() {
        // Create pool with 1MB maximum cache limit
        auto pool = BufferPool::create(1024 * 1024);

        RECON_ASSERT(pool->getTotalAllocatedBytes() == 0, "TEST", "Initial allocation size mismatch");

        {
            // Acquire 1000 bytes (will be rounded up to 1024 power-of-two)
            PooledBuffer buf = pool->acquire(1000);
            RECON_ASSERT(buf.isValid() == true, "TEST", "Acquired buffer was invalid");
            RECON_ASSERT(buf.size() == 1024, "TEST", "Acquired buffer was not power-of-two rounded");
            RECON_ASSERT(buf.data() != nullptr, "TEST", "Acquired buffer memory pointer was null");

            RECON_ASSERT(pool->getTotalAllocatedBytes() == 1024, "TEST", "Pool allocated bytes count mismatch");
            RECON_ASSERT(pool->getCheckedOutBytes() == 1024, "TEST", "Pool checked out size mismatch");
            RECON_ASSERT(pool->getCachedBytes() == 0, "TEST", "Pool cached size should be empty");

            // Fill buffer to verify memory writeability
            for (size_t i = 0; i < buf.size(); ++i) {
                buf.data()[i] = static_cast<uint8_t>(i % 256);
            }
            RECON_ASSERT(buf.data()[500] == 500 % 256, "TEST", "Buffer write/read integrity verification failed");
        } // buf goes out of scope here; destructor automatically recycles it

        RECON_ASSERT(pool->getCheckedOutBytes() == 0, "TEST", "Buffer recycle failed to clean checkout count");
        RECON_ASSERT(pool->getCachedBytes() == 1024, "TEST", "Buffer recycle failed to store cached bytes");

        // Re-acquire buffer of same size (should hit cache)
        {
            PooledBuffer buf2 = pool->acquire(1000);
            RECON_ASSERT(buf2.isValid() == true, "TEST", "Re-acquired buffer was invalid");
            RECON_ASSERT(buf2.size() == 1024, "TEST", "Re-acquired buffer size mismatch");
            RECON_ASSERT(pool->getAllocationHits() == 1, "TEST", "Cache HIT count mismatch");
            RECON_ASSERT(pool->getAllocationMisses() == 1, "TEST", "Cache MISS count mismatch");
        }

        // Clean up pool
        pool->clear();
        RECON_ASSERT(pool->getTotalAllocatedBytes() == 0, "TEST", "Pool clear did not free allocations");
    });

    run_test("Tsdf_Fronto_Parallel_Plane_Zero_Crossing", []() {
        using namespace recon::core;
        using namespace recon::volume;

        TsdfConfig cfg;
        cfg.voxel_size_m = 0.01f;
        cfg.truncation_distance_m = 0.04f;
        cfg.max_weight = 4.0f;
        cfg.max_blocks = 4096;
        cfg.bucket_count = 256;
        cfg.voxel_extent = 32;

        TsdfVolume volume(cfg);

        DepthMap depth;
        depth.width = 16;
        depth.height = 16;
        depth.is_inverse_depth = false;
        depth.values.assign(depth.width * depth.height, 1.0f);

        CameraIntrinsics intrinsics;
        intrinsics.fx = 500.0f;
        intrinsics.fy = 500.0f;
        intrinsics.cx = 8.0f;
        intrinsics.cy = 8.0f;

        CameraPose pose = Matrix4::identity();

        bool ok = integrate_depth_map(depth, pose, intrinsics, volume);
        RECON_ASSERT(ok, "TSDF", "Depth integration should succeed");

        int32_t plane_z_index = static_cast<int32_t>(std::round(1.0f / cfg.voxel_size_m));
        TsdfVoxel* voxel = volume.getVoxel(0, 0, plane_z_index);
        RECON_ASSERT(voxel != nullptr, "TSDF", "Expected voxel near fronto-parallel plane to be created");
        RECON_ASSERT(std::abs(voxel->tsdf) < 1e-4f, "TSDF", "TSDF value should cross zero at the plane depth");
        RECON_ASSERT(voxel->weight >= 1.0f, "TSDF", "Weight should increase after fusion");

        for (int i = 0; i < 3; ++i) {
            ok = integrate_depth_map(depth, pose, intrinsics, volume);
            RECON_ASSERT(ok, "TSDF", "Repeated depth integration should succeed");
        }

        voxel = volume.getVoxel(0, 0, plane_z_index);
        RECON_ASSERT(voxel != nullptr, "TSDF", "Voxel should remain accessible after repeated fusion");
        RECON_ASSERT(voxel->weight <= cfg.max_weight + 1e-4f, "TSDF", "Weight should be capped at maxWeight");
        RECON_ASSERT(std::abs(voxel->weight - cfg.max_weight) < 1e-4f, "TSDF", "Weight should saturate at maxWeight after repeated fusion");
    });

    run_test("Tsdf_Hash_Table_Block_Storage_And_Limits", []() {
        using namespace recon::core;
        using namespace recon::volume;

        TsdfConfig cfg;
        cfg.voxel_size_m = 0.01f;
        cfg.truncation_distance_m = 0.04f;
        cfg.max_weight = 8.0f;
        cfg.max_blocks = 2;
        cfg.bucket_count = 1;
        cfg.block_size = 8;
        cfg.voxel_extent = 16;

        TsdfVolume volume(cfg);

        TsdfVoxel* first = volume.getVoxel(0, 0, 0);
        TsdfVoxel* second = volume.getVoxel(9, 0, 0);
        TsdfVoxel* third = volume.getVoxel(0, 9, 0);

        RECON_ASSERT(first != nullptr, "TSDF", "First voxel block should be inserted");
        RECON_ASSERT(second != nullptr, "TSDF", "Second voxel block should be inserted");
        RECON_ASSERT(third == nullptr, "TSDF", "Over-limit block insertion should be rejected");
        RECON_ASSERT(volume.blockCount() == 2, "TSDF", "Block count should reflect active sparse storage");

        first->tsdf = -0.5f;
        first->weight = 3.0f;
        TsdfVoxel* retrieved = volume.getVoxel(0, 0, 0);
        RECON_ASSERT(retrieved != nullptr, "TSDF", "Existing voxel should be retrievable");
        RECON_ASSERT(std::abs(retrieved->tsdf + 0.5f) < 1e-6f, "TSDF", "Retrieved voxel should preserve stored TSDF values");
        RECON_ASSERT(std::abs(retrieved->weight - 3.0f) < 1e-6f, "TSDF", "Retrieved voxel should preserve stored weights");
    });

    run_test("Mesh_Marching_Cubes_Plane_Sphere_And_Cube_Extraction", []() {
        using namespace recon::mesh;
        using namespace recon::volume;

        TsdfConfig cfg;
        cfg.voxel_size_m = 0.01f;
        cfg.truncation_distance_m = 0.04f;
        cfg.max_weight = 4.0f;
        cfg.max_blocks = 256;
        cfg.bucket_count = 256;
        cfg.block_size = 4;
        cfg.voxel_extent = 16;

        TsdfVolume volume(cfg);
        for (int z = 0; z < static_cast<int>(cfg.block_size); ++z) {
            for (int y = 0; y < static_cast<int>(cfg.block_size); ++y) {
                for (int x = 0; x < static_cast<int>(cfg.block_size); ++x) {
                    TsdfVoxel* voxel = volume.getVoxel(x, y, z);
                    RECON_ASSERT(voxel != nullptr, "MESH", "Synthetic voxel should be created");
                    const float plane_value = (z >= 2) ? 0.5f : -0.5f;
                    voxel->tsdf = plane_value;
                    voxel->weight = 2.0f;
                }
            }
        }

        MeshSegment plane_segment;
        bool ok = extract_mesh_for_block(volume, {0, 0, 0}, plane_segment);
        RECON_ASSERT(ok, "MESH", "Plane mesh extraction should succeed");
        RECON_ASSERT(!plane_segment.vertices.empty(), "MESH", "Plane should emit vertices");
        RECON_ASSERT(!plane_segment.triangles.empty(), "MESH", "Plane should emit triangles");

        TsdfVolume sphere_volume(cfg);
        for (int z = 0; z < static_cast<int>(cfg.block_size); ++z) {
            for (int y = 0; y < static_cast<int>(cfg.block_size); ++y) {
                for (int x = 0; x < static_cast<int>(cfg.block_size); ++x) {
                    TsdfVoxel* voxel = sphere_volume.getVoxel(x, y, z);
                    RECON_ASSERT(voxel != nullptr, "MESH", "Sphere voxel should be created");
                    const float dx = static_cast<float>(x) - 1.5f;
                    const float dy = static_cast<float>(y) - 1.5f;
                    const float dz = static_cast<float>(z) - 1.5f;
                    const float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
                    voxel->tsdf = 1.0f - distance;
                    voxel->weight = 2.0f;
                }
            }
        }

        MeshSegment sphere_segment;
        ok = extract_mesh_for_block(sphere_volume, {0, 0, 0}, sphere_segment);
        RECON_ASSERT(ok, "MESH", "Sphere mesh extraction should succeed");
        RECON_ASSERT(!sphere_segment.vertices.empty(), "MESH", "Sphere should emit vertices");

        TsdfVolume cube_volume(cfg);
        for (int z = 0; z < static_cast<int>(cfg.block_size); ++z) {
            for (int y = 0; y < static_cast<int>(cfg.block_size); ++y) {
                for (int x = 0; x < static_cast<int>(cfg.block_size); ++x) {
                    TsdfVoxel* voxel = cube_volume.getVoxel(x, y, z);
                    RECON_ASSERT(voxel != nullptr, "MESH", "Cube voxel should be created");
                    const bool inside = x >= 1 && x <= 2 && y >= 1 && y <= 2 && z >= 1 && z <= 2;
                    voxel->tsdf = inside ? -0.5f : 0.5f;
                    voxel->weight = 2.0f;
                }
            }
        }

        MeshSegment cube_segment;
        ok = extract_mesh_for_block(cube_volume, {0, 0, 0}, cube_segment);
        RECON_ASSERT(ok, "MESH", "Cube mesh extraction should succeed");
        RECON_ASSERT(!cube_segment.vertices.empty(), "MESH", "Cube should emit vertices");
    });

    run_test("Mesh_Marching_Cubes_Dirty_Block_Incremental_Updates", []() {
        using namespace recon::mesh;
        using namespace recon::volume;

        TsdfConfig cfg;
        cfg.voxel_size_m = 0.01f;
        cfg.truncation_distance_m = 0.04f;
        cfg.max_weight = 4.0f;
        cfg.max_blocks = 256;
        cfg.bucket_count = 256;
        cfg.block_size = 4;
        cfg.voxel_extent = 16;

        TsdfVolume volume(cfg);
        for (int z = 0; z < static_cast<int>(cfg.block_size); ++z) {
            for (int y = 0; y < static_cast<int>(cfg.block_size); ++y) {
                for (int x = 0; x < static_cast<int>(cfg.block_size); ++x) {
                    TsdfVoxel* voxel = volume.getVoxel(x, y, z);
                    RECON_ASSERT(voxel != nullptr, "MESH", "Dirty-block voxel should be created");
                    voxel->tsdf = 0.5f;
                    voxel->weight = 2.0f;
                }
            }
        }

        MeshCache cache;
        bool ok = update_mesh_cache(volume, cache);
        RECON_ASSERT(ok, "MESH", "Initial mesh cache update should succeed");
        RECON_ASSERT(cache.segmentCount() >= 1, "MESH", "Mesh cache should contain at least one segment");

        BlockIndex changed_block{0, 0, 0};
        TsdfVoxel* changed_voxel = volume.getVoxel(0, 0, 0);
        RECON_ASSERT(changed_voxel != nullptr, "MESH", "Changed block voxel should be accessible");
        changed_voxel->tsdf = -0.5f;
        changed_voxel->weight = 2.0f;
        volume.markBlockDirty(changed_block);

        const size_t before_vertices = cache.segments.at(changed_block).vertices.size();
        const size_t before_triangles = cache.segments.at(changed_block).triangles.size();
        const uint64_t initial_revision = cache.segments.at(changed_block).source_revision;
        ok = update_mesh_cache(volume, cache);
        RECON_ASSERT(ok, "MESH", "Incremental mesh cache update should succeed");
        RECON_ASSERT(cache.segments.at(changed_block).vertices.size() > before_vertices, "MESH", "Changed block should produce new mesh geometry");
        RECON_ASSERT(cache.segments.at(changed_block).triangles.size() > before_triangles, "MESH", "Changed block should produce new mesh triangles");
        RECON_ASSERT(cache.segments.at(changed_block).source_revision > initial_revision, "MESH", "Dirty block should receive a newer mesh revision");
    });

    // Restore original assertion handler
    g_assertion_failure_handler = previous_handler;

    // Compile summary
    std::stringstream final_status;
    final_status << "NATIVE UNIT TESTS COMPLETED: Run=" << tests_run 
                 << ", Failed=" << tests_failed << "\n\n" 
                 << report.str();
    
    if (tests_failed > 0) {
        final_status << "\nSTATUS: FAILED";
    } else {
        final_status << "\nSTATUS: SUCCESS";
    }

    return final_status.str();
}

#endif

} // namespace recon::core
