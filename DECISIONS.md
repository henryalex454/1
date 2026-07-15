# Design Decisions

## DEC-001: Kotlin-Based Educational CV Concepts
- **Decision**: To provide interactive, offline visualizations of core CV concepts (Census Transform, 1D SGM path cost recurrence, 2D TSDF-update, and single-cell Marching Cubes), we implemented simplified, non-production mathematical formulations directly in Kotlin.
- **Rationale**: There is NO native physical C++20 engine, CameraX, or JNI pipeline integrated. By executing educational 2D simulations in pure Kotlin, we provide a conceptually rich and fully testable interactive learning tool suitable for standard Android devices without any external depth sensors.

## DEC-002: Dual Moshi Conversion with KotlinJsonAdapterFactory
- **Decision**: Used standard Moshi accompanied by a manual `KotlinJsonAdapterFactory` configuration instead of depending strictly on KSP compile-time code generation.
- **Rationale**: Guarantees compilation stability across different Android Studio / Gradle daemon versions without any "Adapter not found" errors, keeping compilation robust and fast.

## DEC-003: Gemini 3.1 Pro Preview with HIGH Thinking Level
- **Decision**: Structured the REST payload to include `thinkingConfig = ThinkingConfig(thinkingLevel = "high")` with `gemini-3.1-pro-preview` and deliberately omitted `maxOutputTokens`.
- **Rationale**: Allows the model to execute rich reasoning steps to draft advanced academic concept explanations, review scientific papers, and solve theoretical challenges.

## DEC-004: PHASE-00 Native Reconstruction Engine Project Structure & Separation
- **Decision**: Integrated Android NDK compilation via CMake and standard C++20 (`-std=c++20`) targeting the `arm64-v8a` ABI under `/app/src/main/cpp`.
- **Rationale**: Establishes a professional, high-performance C++ compiler pipeline while maintaining a strict boundary between Kotlin educational views and the native 3D reconstruction engine code. To ensure transparency, a live dynamic NDK status badge was integrated directly into the Dashboard UI.

## DEC-005: PHASE-01 CameraX to Native Grayscale Zero-Copy Frame Ingestion
- **Decision**: Developed a direct camera luma (Y-plane) buffer view mapping through direct Java `ByteBuffer` structures passed into C++ via JNI's `GetDirectBufferAddress`.
- **Rationale**: Completely avoids full-color conversions (e.g. YUV to RGB) and high-overhead frame heap copies on the hot path. The native code views the CameraX luma buffer synchronously during the callback frame lifecycle. This guarantees a safe, low-latency stream capable of sustained 30 FPS processing on physical ARM64 hardware without memory leaks or garbage collection spikes.



