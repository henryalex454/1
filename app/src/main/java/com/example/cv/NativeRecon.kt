package com.example.cv

import android.util.Log

object NativeRecon {
    private const val TAG = "NativeRecon"
    private var isLoaded = false

    init {
        try {
            System.loadLibrary("native_recon_engine")
            isLoaded = true
            Log.i(TAG, "Successfully loaded native_recon_engine dynamic library.")
        } catch (e: UnsatisfiedLinkError) {
            Log.e(TAG, "Failed to load native_recon_engine library: ${e.message}")
        }
    }

    fun isEngineLoaded(): Boolean = isLoaded

    external fun getEngineVersion(): String
    
    external fun runNativeTests(): String

    external fun processFrame(
        lumaBuffer: java.nio.ByteBuffer,
        lumaSize: Int,
        width: Int,
        height: Int,
        rowStride: Int,
        timestampNs: Long,
        rotationDegrees: Int,
        fx: Float,
        fy: Float,
        cx: Float,
        cy: Float
    ): Float
}
