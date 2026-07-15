package com.example

import android.content.Context
import androidx.test.core.app.ApplicationProvider
import com.example.camera.FrameStats
import com.example.cv.NativeRecon
import org.junit.Assert.*
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner
import org.robolectric.annotation.Config
import java.nio.ByteBuffer

@RunWith(RobolectricTestRunner::class)
@Config(sdk = [36])
class CameraXPipelineTest {

    @Test
    fun testFrameStatsDataStructure() {
        val stats = FrameStats(
            width = 1280,
            height = 720,
            rowStride = 1280,
            bufferSize = 1280 * 720,
            timestampNs = 1626000000000L,
            rotation = 90,
            avgLuma = 127.5f,
            fps = 30.0
        )

        assertEquals(1280, stats.width)
        assertEquals(720, stats.height)
        assertEquals(1280, stats.rowStride)
        assertEquals(1280 * 720, stats.bufferSize)
        assertEquals(1626000000000L, stats.timestampNs)
        assertEquals(90, stats.rotation)
        assertEquals(127.5f, stats.avgLuma, 0.001f)
        assertEquals(30.0, stats.fps, 0.001)
    }

    @Test
    fun testNativeReconLoadState() {
        // Since we are running on host JVM with Robolectric, we verify that the method exits gracefully 
        // without throwing unhandled SDK-mocking or logging exceptions when calling loader query.
        try {
            val isLoaded = NativeRecon.isEngineLoaded()
            // We expect false on headless testing environments since libnative_recon_engine.so is built for arm64-v8a
            assertFalse(isLoaded)
        } catch (e: Throwable) {
            fail("NativeRecon.isEngineLoaded() threw an exception: ${e.message}")
        }
    }

    @Test
    fun testBufferAllocationAndSizing() {
        // Ensure standard direct ByteBuffer allocation matches expectations for luma buffer
        val width = 640
        val height = 480
        val size = width * height
        val buffer = ByteBuffer.allocateDirect(size)

        assertTrue(buffer.isDirect)
        assertEquals(size, buffer.remaining())

        // Test writing dummy pixel values
        for (i in 0 until size) {
            buffer.put(i, (i % 256).toByte())
        }

        assertEquals(0, buffer.get(0).toInt())
        assertEquals(1, buffer.get(1).toInt())
    }
}
