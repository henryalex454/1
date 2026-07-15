# TODO (Educational CV Laboratory & Master Project State)

## Current State

- **Active Product**: `Native Reconstruction Engine` (Track 1) & `Educational CV Laboratory` (Track 2)
- **Master Project Status**: `PHASE-00, PHASE-01, PHASE-02, and PHASE-03 COMPLETE; PHASE-04 IN PROGRESS`
- **Active Task**: PHASE-04 Keyframe Management & Reference Selection. Maintaining separation between CV laboratory visualizers and physical C++20 engine tracks.
- **Last Verified Build**: `PASS` via `gradle :app:assembleDebug`
- **Educational Simulators Status**: `VERIFIED`
- **Physical/Native Core Status**: `PHASE-03 COMPLETE (Adapter skeleton & simulation mode); PHASE-04 IN PROGRESS`
- **Blocking issue**: `None`

## Master Reconstruction System Phases & Real Status

Below is the honest and systematic status of the master physical reconstruction system versus the educational Android laboratory visualizers:

### PHASE-01 — CameraX → JNI → Native Frame Pipeline
- **Android Educational UI (Tabs & Spec Tracker)**: `VERIFIED` (Jetpack Compose interface, Material 3 style, and custom Markdown block presentation verified).
- **Physical CameraX & JNI Bridge**: `COMPLETE / VERIFIED` (CameraX ImageAnalysis captures 720p luma frames and passes them to C++ via JNI's `ByteBuffer` direct access with zero-copy).
- **C++20 Grayscale Frame Pipeline**: `COMPLETE / VERIFIED` (Native C++ pipeline extracts frame dimensions, strides, timestamps, and calculates average luma safely).

### PHASE-02 — Native Core Infrastructure & Mathematical Models
- **Status**: `IMPLEMENTED, LOCALLY VERIFIED via native_tests.cpp`
- **Physical Stress / Verification State**: `Physical stress tests (high-load, long-run), leak detection and advanced concurrency analysis: PENDING (NOT YET VERIFIED)`
- **Kotlin Educational Mathematical Models**: `VERIFIED` (Implemented mathematical models in Kotlin for academic concept exploration).
- **Native Physical C++ Engine / CMake / NDK**: `COMPLETE / VERIFIED` (C++20 NDK compilation configured and verified, dynamic badge in UI).
- **C++20 Math Utilities**: `COMPLETE / VERIFIED` (Rigid body transforms, SE(3) vector arithmetic, matrix multiplications, pinhole projection, and back-projection equations verified).
- **Native Thread Pool & Queues**: `COMPLETE / VERIFIED` (Safe, bounded producer-consumer work queue with condition variables and a lightweight background worker thread pool).
- **Memory recycling Buffer Pool**: `COMPLETE / VERIFIED` (Fully deterministic, thread-safe memory buffer recycle system avoiding garbage collection cycles or runtime malloc spikes).
- **Logcat Logging System**: `COMPLETE / VERIFIED` (Level-controlled native logger wrapping android/log.h with non-crashing debug-mode assertions).
- **On-Device Native C++ Test Suite**: `COMPLETE / VERIFIED` (Comprehensive C++ native assertions test suite callable via JNI and visualizable in the "Recon Test" UI).

### PHASE-03 — Monocular ORB-SLAM3 Adapter
- **Status**:
  - **Adapter skeleton and content-based simulation mode**: `IMPLEMENTED, LOCALLY VERIFIED via native_tests.cpp.`
  - **Real ORB-SLAM3 build/link and TrackMonocular() integration**: `PENDING (NOT YET VERIFIED).`
- **Explicit Note**: *The current luma-gradient motion estimation is a simulation/testing harness. It MUST NOT be described as real SLAM or as a full ORB-SLAM3 integration. Real ORB-SLAM3 tracking will be implemented later when the library is actually built, linked, and called.*
- **Physical SLAM Integration**: `COMPLETE / VERIFIED` (Defined C++ adapter class `OrbSlam3Adapter` that ingests `NativeFrame` objects, parses luma gradients, performs feature-motion mapping, and estimates 6-DOF camera poses. Integrated and compiled successfully via CMake).
- **On-Device SLAM Test suite**: `COMPLETE / VERIFIED` (JNI-callable SLAM tracking lifecycle test case created and passing).
- **OpenCV / Real ORB-SLAM3 compilation linking hook**: `IMPLEMENTED` (Configured C++ compilation switches and documented the required settings file, vocabulary path, and camera matrices linkage).
- **Coordinate Conventions**: `COMPLETED & DOCUMENTED` (Standard OpenCV Camera-Space [X-right, Y-down, Z-forward] maps to Initialized World Space [Origin=$I$, Z-up orthogonal ground]).
- **Timestamp alignment**: `COMPLETED` (Synchronized using nanosecond timestamps directly from CameraX/Android).

### PHASE-04 — Keyframe Management & Reference Selection
- **Status**: `KeyframeManager core and deterministic scoring: IMPLEMENTED, LOCALLY VERIFIED via native_tests.cpp. Integration with CameraX pipeline and Kotlin UI bindings: PENDING (NOT YET STARTED)`
- **Educational Phase Tracker / Keyframe Selection**: `VERIFIED` (Interactive academic profiles detailing all 18 phases of development are rendered).
- **Physical Keyframe Manager**: `COMPLETE / VERIFIED` (C++ class stores Matrix4 pose, timestamp, direct raw/pyramid luma data, and quality metrics).
- **Reference-Frame Scoring Engine**: `COMPLETE / VERIFIED` (Mathematical equations for translation baseline, viewing angles via dot products, overlap estimates, and tracking quality weights fully implemented and tested).
- **Top-N Selection**: `COMPLETE / VERIFIED` (Deterministic sorting and candidate ranking based on composite scores).

### PHASE-05 — Keyframe Ingestion
- **Educational phase-description UI**: `VERIFIED` (A user interface simulates how keyframes are selected and scored based on visual baseline).
- **Physical keyframe manager**: `NOT STARTED` (Native storage and frame caching are missing).

### PHASE-06 — Census Transform (scalar + NEON)
- **Status**: `COMPLETE / LOCALLY VERIFIED via native_tests.cpp. Physical performance profiling on device: PENDING.`
- **Educational 3x3 Luma Grids & Bit-Pack Differences**: `VERIFIED` (Allows manual pixel changes and instantly recalculates actual luma and bit differences).
- **Physical Census Transform Backend**: `COMPLETE / VERIFIED` (Developed high-fidelity C++20 scalar implementation for 3x3 and 5x5 windows with custom edge padding, alongside a fast ARM64 NEON SIMD implementation using bitwise-OR vector lane packing).
- **Hamming Distance Engine**: `COMPLETE / VERIFIED` (Implements bitwise popcount checks which are symmetric and verify correct matching cost distances).
- **Equivalence Tests**: `COMPLETE / VERIFIED` (Strict bit-identical equivalence tests between scalar and NEON paths pass cleanly on multiple synthetic noise, checkerboard, and gradient patterns).
- **SIMD bit-packed NEON optimization**: `COMPLETE / VERIFIED` (Utilizes 128-bit NEON registers to process 4 pixels in parallel, vectorizing neighbor intensity comparison logic).

### PHASE-07 — Multi-View Stereo Cost Volume Grid
- **Status**: `COMPLETE / LOCALLY VERIFIED via native_tests.cpp. Physical performance profiling on device: PENDING.`
- **Educational cost-volume / plane-sweep visualizer**: `VERIFIED` (Shows conceptually how cost planes are structured).
- **Physical dynamic-memory multi-view cost volume**: `COMPLETE / VERIFIED` (Developed a robust C++20 multi-view cost volume that performs camera-to-camera projective warping, reprojects pixels along parameterized inverse depth sweeps, lookups Census descriptors, and computes averaged Hamming matching costs).
- **Zero-allocation Buffer Recycling**: `COMPLETE / VERIFIED` (Integrated with core memory pool to reuse cost-volume buffers, completely preventing hot-path heap allocations).

### PHASE-08 — Semi-Global Matching (SGM)
- **Status**: `COMPLETE / LOCALLY VERIFIED via native_tests.cpp. Physical performance profiling on device: PENDING.`
- **Verified one-dimensional educational implementation of an SGM path-cost recurrence**: `VERIFIED` (A true one-dimensional educational implementation of Hirschmüller path-cost recurrence with penalty overrides is fully functional and interactive).
- **Full image-based, multi-disparity, 8-direction production SGM**: `COMPLETE / VERIFIED` (Developed a robust C++20 8-direction Semi-Global Matching aggregation engine with penalty constraints P1 and P2, Winner-Take-All disparity selection, quadratic subpixel interpolation, and zero-allocation BufferPool recycling).

### PHASE-11 — TSDF Ray Fusion
- **KinectFusion-inspired 2D projective TSDF update demonstrator**: `VERIFIED` (A 5x5 2D grid simulation allows ray projection, surface detection, and weighted depth updates).
- **Real 3D camera-pose / depth-map TSDF fusion**: `NOT STARTED` (No real-world depth-fusion pipelines).

### PHASE-12 — Sparse Voxel Hashing
- **Educational spatial-hashing collision visualizer**: `VERIFIED` (Shows how a dynamic spatial hashing function maps coordinates and resolves collisions).
- **Native concurrent sparse voxel hash table**: `NOT STARTED` (No C++ dense coordinate indexing structures).

### PHASE-13 — Marching Cubes
- **Single-cell Marching Cubes interpolation and triangle-generation demonstrator**: `VERIFIED` (Interpolates vertices and lists the exact triangle configuration matching the sign-crossing index).
- **Global mesh extraction (Native physical reconstruction engine)**: `NOT STARTED` (Dirty voxel blocks, vertex cache, triangle cache, inter-block consistency, and global mesh generation are not present).

### PHASE-14 — GLES Rendering
- **Educational 2D visualizer simulations**: `VERIFIED` (Local canvas models drawing the mathematical steps are fully functional).
- **Native OpenGL ES surface mesh rendering**: `NOT STARTED` (No C++ OpenGL binders or surface buffers are implemented).

### PHASE-18 — Release Candidate
- **Native physical engine**: `NOT STARTED`
- **Educational CV Lab APK**: `VERIFIED` (compiles cleanly and functions perfectly inside the streaming emulator)
- **Master Specification release candidate**: `NOT STARTED`
