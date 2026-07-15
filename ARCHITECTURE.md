# Architecture Design Document (Educational CV Laboratory)

## Module Flow

```text
       UI Interaction (Dashboard / CV Labs / AI Terminal)
                                │
                                ▼
                       ReconViewModel
              ┌─────────────────┴─────────────────┐
              ▼                                   ▼
      Educational Concepts                  Gemini API Client
 (Census, SGM, TSDF, MC)                (Retrofit / Moshi Client)
              │                                   │
              ▼                                   ▼
Kotlin Concept Simulators (Local)     Thinking-Mode AI Engine (Cloud)
```

## Description of Layers

1. **Presentation Layer (`MainActivity`, `ReconScreens.kt`)**: Uses pure Jetpack Compose (Material 3) to render tabs. Supports custom block markdown rendering with monospaced code blocks.
2. **ViewModel Layer (`ReconViewModel.kt`)**: Maintains state for active simulators, phase details, and message chains. Runs all background network processes under coroutines.
3. **Educational Concept Simulator Layer (`CvSimulators.kt`)**: Performs simplified, non-production math calculations for a 3x3 Census Transform, a 1D SGM path cost recurrence, a 2D KinectFusion-inspired 5x5 TSDF-update, and a single-cell Marching Cubes edge configuration.
4. **Network / API Layer (`GeminiNetwork.kt`)**: Connects via Retrofit to `gemini-3.1-pro-preview` using a configured `ThinkingConfig` with a high level of reasoning.

