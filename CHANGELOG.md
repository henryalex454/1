# Changelog

All notable changes to the Mobile3DRecon Studio project will be documented in this file.

## [1.0.0] - 2026-07-12

### Added
- **Core Architecture & Jetpack Compose Layout**: Established an Android educational computer-vision laboratory interface using a modern Material 3, edge-to-edge, single-view tabbed architecture. This includes Spec Tracking, Interactive CV Laboratory, and an AI Terminal.
- **Academic Phase Tracking System**: Integrated description profiles, objectives, and AI-interrogation hooks for all 18 development phases of a monocular dense 3D reconstruction system.
- **Interactive Educational CV Laboratory**:
  - **Census Transform**: Built an educational pixel-grid input demonstrator using a 3x3 pixel intensity matrix doing luma calculations and bit string differences. Note: CameraX, JNI, and native image pipelines are NOT STARTED.
  - **Semi-Global Matching (SGM)**: Implemented a verified one-dimensional educational implementation of an SGM path-cost recurrence (Hirschmüller dynamic path cost aggregation with gradient-aware penalties and green WTA disparity highlighted pathing). Note: This is not a full image-based, multi-disparity, 8-direction production SGM.
  - **TSDF Fusion Ray Caster**: Programmed a KinectFusion-inspired 2D projective TSDF update demonstrator on a 5x5 grid (ray projection, surface bounding, and weighted averages). Note: This is not a real-time camera-pose/depth-map TSDF fusion.
  - **Marching Cubes Case Finder**: Synthesized a single-cell Marching Cubes interpolation and triangle-generation demonstrator representing intersection crossings. Note: Global mesh extraction, vertex caches, triangle caches, inter-block consistency, and native phases are NOT STARTED.
- **High-Thinking AI Integration**: Configured `gemini-3.1-pro-preview` with `ThinkingLevel.HIGH` to handle complex scientific inquiries, theoretical C++ code optimizations, and academic reference questions.
- **Moshi & Retrofit Networking**: Created clean network layers with 90s connection thresholds for stable communication with cloud models.

## [1.1.0] - 2026-07-12

### Added
- **CameraX Video Stream Pipeline**: Configured CameraX ImageAnalysis to capture luma (Y) plane frames at target 30 FPS.
- **JNI Frame Delivery Bridge**: Created `NativeRecon.processFrame` JNI method to pass direct `ByteBuffer` views of the camera luma buffer to C++ without copying.
- **C++20 Native Grayscale Processing**: Defined standard `NativeFrame` struct and `NativeFramePipeline` verifying buffer sizes, strides, coordinates, and computing average brightness.
- **"Recon Test" Live UI Tab**: Added a dedicated real-time dynamic camera viewport in MainActivity displaying native pipeline metrics (width, height, stride, luma average, FPS, and timestamps).
- **Graceful Camera Permission Flow**: Integrated Accompanist permissions to request and handle standard `android.permission.CAMERA` dynamically in the UI.


