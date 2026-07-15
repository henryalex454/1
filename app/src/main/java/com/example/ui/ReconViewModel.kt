package com.example.ui

import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import com.example.BuildConfig
import com.example.cv.*
import com.example.network.*
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext

data class ChatMessage(
    val sender: String, // "user" or "assistant"
    val text: String,
    val isThinking: Boolean = false
)

data class SpecPhase(
    val id: String,
    val title: String,
    val description: String,
    val status: String, // "Not Started", "In Progress", "Complete"
    val keyObjectives: List<String>
)

class ReconViewModel : ViewModel() {

    // --- Gemini API & Chat State ---
    private val _messages = MutableStateFlow<List<ChatMessage>>(
        listOf(
            ChatMessage(
                sender = "assistant",
                text = "Welcome to Mobile3DRecon Studio! I am your Lead Core Reconstruction Engineer. I run on gemini-3.1-pro-preview with HIGH thinking level enabled. Ask me anything about Census transforms, 8-path SGM, sparse voxel hashing, or C++20 NEON code generation."
            )
        )
    )
    val messages: StateFlow<List<ChatMessage>> = _messages.asStateFlow()

    var isThinking by mutableStateOf(false)
        private set

    var apiError by mutableStateOf<String?>(null)

    // --- Interactive Simulator States ---
    
    // 1. Census state
    var censusGridLeft by mutableStateOf(Array(3) { IntArray(3) { 128 } })
    var censusGridRight by mutableStateOf(Array(3) { IntArray(3) { 128 } })
    var censusResultLeft by mutableStateOf(0)
    var censusResultRight by mutableStateOf(0)
    var censusHammingDistance by mutableStateOf(0)

    // 2. SGM state
    var sgmIntensityRow by mutableStateOf(intArrayOf(100, 110, 105, 180, 185, 175))
    var sgmMatchingCosts by mutableStateOf(
        Array(6) { i ->
            // Let's create some dummy matching costs showing a target plane at disparity 2
            val costs = intArrayOf(25, 20, 5, 18, 30) // Disparities 0 to 4
            // Add some variation per pixel
            costs.map { it + (i % 2) * 2 }.toIntArray()
        }
    )
    var sgmP1 by mutableStateOf(10)
    var sgmP2 by mutableStateOf(40)
    var sgmResult by mutableStateOf<SgmResult?>(null)

    // 3. TSDF state
    // Let's simplify with a 5x5 grid of voxels
    var tsdfVoxels by mutableStateOf(
        List(25) { idx ->
            val vx = (idx % 5) * 0.2f + 0.1f
            val vy = (idx / 5) * 0.2f + 0.1f
            Voxel(vx, vy, tsdf = 1.0f, weight = 0.0f)
        }
    )
    var tsdfCameraX by mutableStateOf(0.0f)
    var tsdfCameraY by mutableStateOf(-0.2f)
    var tsdfSurfaceDepth by mutableStateOf(0.6f)
    var tsdfTruncationLimit by mutableStateOf(0.15f)

    // 4. Marching Cubes state
    // 8 corner values of a cube
    var mcCorners by mutableStateOf(floatArrayOf(0.5f, 0.5f, -0.2f, 0.5f, -0.3f, 0.5f, 0.5f, 0.5f))
    var mcTriangles by mutableStateOf<List<Triangle>>(emptyList())

    // --- Spec Phases Tracking State ---
    val specPhases = listOf(
        SpecPhase(
            "PHASE-00", "Repository Governance & Separation",
            "Establish CMake project structure for C++20/NDK reconstruction engine, separated from existing Kotlin Educational CV Laboratory.",
            "Complete (Lab / NDK Setup); Native: In Progress",
            listOf("C++20 Dynamic Library configuration for arm64-v8a", "Separate NDK project directories", "Truthful project status governance documentation")
        ),
        SpecPhase(
            "PHASE-01", "CameraX Frame Pipeline",
            "Implement CameraX to native grayscale frame bridge. Educational CV Lab: VERIFIED. Native engine: NOT STARTED.",
            "Lab: VERIFIED; Native: NOT STARTED",
            listOf("CameraX preview provider (Educational UI)", "JNI Frame passing buffer interface", "Zero-copy Native Frame Allocator")
        ),
        SpecPhase(
            "PHASE-02", "Native Core Infrastructure",
            "Implement basic C++20 modules, thread pool, event loop, and logging. Educational CV Lab: VERIFIED. Native engine: NOT STARTED.",
            "Lab: VERIFIED; Native: NOT STARTED",
            listOf("C++20 Concept validation libraries", "Thread-safe event queues", "Memory-aligned pool structures")
        ),
        SpecPhase(
            "PHASE-03", "CameraX to Native Pipeline luma extraction",
            "Direct luma plane extraction with stride alignment. Educational pixel-grid input demonstrator VERIFIED; CameraX, JNI and native image pipeline NOT STARTED.",
            "Lab: VERIFIED; Native: NOT STARTED",
            listOf("Educational pixel-grid luma demonstrator", "ImageProxy plane buffer mapping", "Zero-copy Native image stream")
        ),
        SpecPhase(
            "PHASE-04", "ORB-SLAM3 Adapter",
            "Establish monocular 6-DOF tracking. Educational UI: VERIFIED. Native ORB-SLAM3 integration: NOT STARTED.",
            "Lab: VERIFIED; Native: NOT STARTED",
            listOf("Monocular pose retrieval wrapper", "Intrinsics matrix calibration loader", "Relocalization state listener")
        ),
        SpecPhase(
            "PHASE-05", "Keyframe System",
            "Keyframe selection, covisibility scoring, and top-N cache. Educational phase-description UI: VERIFIED. Keyframe Manager: NOT STARTED.",
            "Lab: VERIFIED; Native: NOT STARTED",
            listOf("Educational phase-description UI", "Baseline angle selection score", "Covisibility matrix updates")
        ),
        SpecPhase(
            "PHASE-06", "Census Transform (NEON)",
            "3x3 bit-packed Census Transform with ARM NEON. Educational 3x3 Luma Grids: VERIFIED. Native C++ NEON engine: NOT STARTED.",
            "Lab: VERIFIED; Native: NOT STARTED",
            listOf("Interactive 3x3 grid simulator", "Native scalar Census", "NEON SIMD vectorization implementation")
        ),
        SpecPhase(
            "PHASE-07", "Multi-View Stereo Cost Volume",
            "Warp-based inverse depth projective geometry cost volumes. Educational cost-volume / plane-sweep visualizer: VERIFIED. Physical dynamic-memory multi-view cost volume: NOT STARTED.",
            "Lab: VERIFIED; Native: NOT STARTED",
            listOf("Educational cost-volume / plane-sweep visualizer", "Depth hypotheses plane sampler", "Multi-view cost aggregation maps")
        ),
        SpecPhase(
            "PHASE-08", "Semi-Global Matching (SGM)",
            "Verified one-dimensional educational implementation of an SGM path-cost recurrence. Full multi-disparity 8-direction production SGM: NOT STARTED.",
            "Lab: VERIFIED; Native: NOT STARTED",
            listOf("1D educational SGM path recurrence with penalties", "WTA (Winner-Take-All) disparity path highlights", "Subpixel parabolic fitting")
        ),
        SpecPhase(
            "PHASE-09", "Confidence Filtering & Validation",
            "Filter disparities using Left-Right consistency and shape cues. Educational visualizer: VERIFIED. Native engine: NOT STARTED.",
            "Lab: VERIFIED; Native: NOT STARTED",
            listOf("Left-Right consistency check simulator", "Dynamic noise rejection thresholds", "Uniqueness bounds validation")
        ),
        SpecPhase(
            "PHASE-11", "TSDF Fusion",
            "KinectFusion-inspired 2D projective TSDF update demonstrator. Real camera-pose / depth-map TSDF fusion: NOT STARTED.",
            "Lab: VERIFIED; Native: NOT STARTED",
            listOf("2D projective TSDF 5x5 grid update demonstrator", "Ray projection mapping", "Weighted running averages and truncation limit")
        ),
        SpecPhase(
            "PHASE-12", "Sparse Voxel Hashing",
            "Scalable block hashing with collision resolution. Educational spatial-hashing collision visualizer: VERIFIED. Native concurrent sparse voxel hash table: NOT STARTED.",
            "Lab: VERIFIED; Native: NOT STARTED",
            listOf("Educational spatial-hashing collision visualizer", "Dynamic bucket allocation chains", "Concurrent block allocation")
        ),
        SpecPhase(
            "PHASE-13", "Incremental Marching Cubes",
            "Single-cell Marching Cubes interpolation and triangle-generation demonstrator VERIFIED. Global mesh extraction: NOT STARTED.",
            "Lab: VERIFIED; Native: NOT STARTED",
            listOf("Single-cell Marching Cubes edge configuration simulator", "Vertex linear interpolation calculations", "Dirty voxel blocks, vertex/triangle caches, incremental global mesh extraction")
        ),
        SpecPhase(
            "PHASE-14", "OpenGL ES Renderer",
            "Mesh rendering surface overlay. Educational 2D visualizer simulations: VERIFIED. Native OpenGL ES surface mesh rendering: NOT STARTED.",
            "Lab: VERIFIED; Native: NOT STARTED",
            listOf("Educational 2D visualizer simulations", "Native OpenGL surface buffers", "Mesh rendering and lighting overlays")
        ),
        SpecPhase(
            "PHASE-18", "Release Candidate",
            "Deployable candidate packages. Educational CV Lab APK: VERIFIED. Native physical engine: NOT STARTED. Master Specification release candidate: NOT STARTED.",
            "Lab: VERIFIED; Native: NOT STARTED",
            listOf("Educational CV Lab APK", "Native physical engine", "Master Specification release candidate")
        )
    )

    var selectedPhase by mutableStateOf(specPhases[6])

    init {
        // Run initial computations for the simulators
        runCensusCompute()
        runSgmCompute()
        runTsdfCompute()
        runMarchingCubesCompute()
    }

    // --- Interactive Simulator Logic ---

    fun updateCensusPixel(isLeft: Boolean, row: Int, col: Int, value: Int) {
        val grid = if (isLeft) censusGridLeft else censusGridRight
        grid[row][col] = value
        if (isLeft) {
            censusGridLeft = grid.map { it.clone() }.toTypedArray()
        } else {
            censusGridRight = grid.map { it.clone() }.toTypedArray()
        }
        runCensusCompute()
    }

    private fun runCensusCompute() {
        censusResultLeft = CensusTransform.computeCensus3x3(censusGridLeft, 1, 1)
        censusResultRight = CensusTransform.computeCensus3x3(censusGridRight, 1, 1)
        censusHammingDistance = CensusTransform.computeHammingDistance(censusResultLeft, censusResultRight)
    }

    fun updateSgmMachingCost(pixelIdx: Int, disparityIdx: Int, cost: Int) {
        val costs = sgmMatchingCosts.map { it.clone() }.toTypedArray()
        costs[pixelIdx][disparityIdx] = cost
        sgmMatchingCosts = costs
        runSgmCompute()
    }

    fun updateSgmIntensity(pixelIdx: Int, intensity: Int) {
        val ints = sgmIntensityRow.clone()
        ints[pixelIdx] = intensity
        sgmIntensityRow = ints
        runSgmCompute()
    }

    fun runSgmCompute() {
        sgmResult = SemiGlobalMatching.compute1DSgmLeftToRight(
            matchingCosts = sgmMatchingCosts,
            intensities = sgmIntensityRow,
            p1Base = sgmP1,
            p2Base = sgmP2
        )
    }

    fun fireTsdfRay(surfaceDepth: Float) {
        tsdfSurfaceDepth = surfaceDepth
        runTsdfCompute()
    }

    fun resetTsdf() {
        tsdfVoxels = List(25) { idx ->
            val vx = (idx % 5) * 0.2f + 0.1f
            val vy = (idx / 5) * 0.2f + 0.1f
            Voxel(vx, vy, tsdf = 1.0f, weight = 0.0f)
        }
    }

    private fun runTsdfCompute() {
        val voxelsCopy = tsdfVoxels.map { it.copy() }
        for (v in voxelsCopy) {
            TsdfFusion.fuseVoxel(
                cameraX = tsdfCameraX,
                cameraY = tsdfCameraY,
                voxel = v,
                surfaceDepth = tsdfSurfaceDepth,
                truncationLimit = tsdfTruncationLimit,
                maxWeight = 10.0f,
                observationWeight = 1.0f
            )
        }
        tsdfVoxels = voxelsCopy
    }

    fun updateMcCorner(index: Int, tsdf: Float) {
        val arr = mcCorners.clone()
        arr[index] = tsdf
        mcCorners = arr
        runMarchingCubesCompute()
    }

    private fun runMarchingCubesCompute() {
        mcTriangles = MarchingCubes.triangulateCube(mcCorners)
    }

    // --- Gemini Chat Actions ---

    fun sendMessage(text: String) {
        if (text.isBlank()) return

        val userMessage = ChatMessage("user", text)
        _messages.value = _messages.value + userMessage
        isThinking = true
        apiError = null

        val apiKey = BuildConfig.GEMINI_API_KEY
        if (apiKey.isBlank() || apiKey == "MY_GEMINI_API_KEY") {
            isThinking = false
            apiError = "GEMINI_API_KEY is not configured! Please enter your key in the AI Studio Secrets panel."
            _messages.value = _messages.value + ChatMessage(
                "assistant",
                "⚠️ API Key Missing! I cannot execute high-thinking queries without a valid GEMINI_API_KEY. Please load your Gemini Key in the Secrets Panel in AI Studio and make sure it corresponds to GEMINI_API_KEY."
            )
            return
        }

        viewModelScope.launch {
            try {
                val apiHistory = _messages.value.map {
                    Content(parts = listOf(Part(text = it.text)))
                }

                // Call direct REST service on Dispatchers.IO
                val response = withContext(Dispatchers.IO) {
                    val request = GenerateContentRequest(
                        contents = apiHistory,
                        generationConfig = GenerationConfig(
                            thinkingConfig = ThinkingConfig(thinkingLevel = "high"),
                            temperature = 0.7f
                        ),
                        systemInstruction = Content(
                            parts = listOf(
                                Part(
                                    text = """You are the Lead Core Reconstruction Engineer for the Mobile3DRecon project.
Your expertise is high-performance C++20 computer vision, SLAM, SGM, and sparse voxel hashing on Android platforms.
Answer questions with technical precision. Provide robust, clean C++20 NEON vector codes, mathematical formulas, and citation paths where appropriate.
Since the user requests thinking mode using the gemini-3.1-pro-preview model, make sure you show highly detailed, step-by-step math and engineering reasoning."""
                                )
                            )
                        )
                    )
                    RetrofitClient.service.generateContent(apiKey, request)
                }

                val assistantResponseText = response.candidates?.firstOrNull()?.content?.parts?.firstOrNull()?.text
                    ?: "No response from model. Please verify the API key and connection."

                _messages.value = _messages.value + ChatMessage("assistant", assistantResponseText)

            } catch (e: Exception) {
                apiError = e.message
                _messages.value = _messages.value + ChatMessage(
                    "assistant",
                    "❌ Error making API request: ${e.localizedMessage ?: e.message}. Please verify internet access and API key validity."
                )
            } finally {
                isThinking = false
            }
        }
    }

    fun askAboutPhase(phase: SpecPhase) {
        selectedPhase = phase
        val prompt = "Give me a deep-dive engineering breakdown for ${phase.id}: ${phase.title}. Include the math and explain how to implement its key objectives: ${phase.keyObjectives.joinToString(", ")} using high-performance C++20."
        sendMessage(prompt)
    }
}
