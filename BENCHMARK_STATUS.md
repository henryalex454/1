# Timing & Observation Status (Educational CV Laboratory)

## Dense Reconstruction Motor Benchmarks (Physical Pipeline)

- **Physical C++ JNI Pipeline Performance**: `NOT STARTED` (No native compiler benchmarks run)
- **Dense Depth Map Generation (fps)**: `NOT STARTED`
- **TSDF Ray-Fusion Execution Time (ms)**: `NOT STARTED`
- **Sparse Voxel Hashing Insertion & Ray-cast Latency**: `NOT STARTED`
- **Incremental Mesh Extraction (OpenGL ES render loop)**: `NOT STARTED`

## Informal UI Timing Observations (Local Emulator Baseline)

Since no physical device was connected, and no formal automated micro-benchmarking harness (with CPU core pinning, thread control, warmup rounds, sample distribution sizes, and p95 latency plots) was run, the values below represent **informal UI timing observations** in a standard web-streamed Android emulator environment:

- **3x3 Census Bitwise Operations**: `< 1 ms` (Instantaneous local UI update)
- **1D SGM Recurrence (16 disparities, 6 path coordinates)**: `< 2 ms` (Direct local Kotlin calculations)
- **2D Projective TSDF Grid Update (5x5 Voxel Matrix)**: `< 1 ms` (Direct local coordinate projection)
- **Single-cell Marching Cubes Intersect**: `< 1 ms` (Local edge interpolation table lookup)

These timing measurements are entirely casual observations of in-memory Kotlin calculation speeds under UI redraws. They must not be interpreted as rigorous performance benchmarks or system throughput indicators.
