// Copyright 2023-2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

package org.citra.citra_emu.camera

import android.graphics.Bitmap
import androidx.activity.result.PickVisualMediaRequest
import androidx.activity.result.contract.ActivityResultContracts
import androidx.annotation.Keep
import androidx.core.graphics.drawable.toBitmap
import coil.executeBlocking
import coil.imageLoader
import coil.request.ImageRequest
import org.citra.citra_emu.CitraApplication
import org.citra.citra_emu.NativeLibrary

// Used in native code.
object StillImageCameraHelper {
    private val filePickerLock = Object()
    private var filePickerPath: String? = null
    private var filePickerDone = false

    // Opens file picker for camera, and waits for what the user does there: the picture's
    // path, or null where the picker is left without one (the emulation thread waits here:
    // every way out of the picker has to end the wait, or the game stands still for good).
    @Suppress("unused")
    @Keep
    @JvmStatic
    fun openFilePicker(): String? {
        val emulationActivity = NativeLibrary.sEmulationActivity.get() ?: return null
        synchronized(filePickerLock) {
            filePickerPath = null
            filePickerDone = false
        }

        // At this point, we are assuming that we already have permissions as they are
        // needed to launch a game
        emulationActivity.runOnUiThread {
            try {
                val request = PickVisualMediaRequest.Builder()
                    .setMediaType(ActivityResultContracts.PickVisualMedia.ImageOnly).build()
                emulationActivity.openImageLauncher.launch(request)
            } catch (e: Exception) {
                // (no picker on this system, or the activity is on its way out)
                onFilePickerResult(null)
            }
        }
        synchronized(filePickerLock) {
            while (!filePickerDone) {
                try {
                    filePickerLock.wait()
                } catch (ignored: InterruptedException) {
                }
            }
            return filePickerPath
        }
    }

    // Called from EmulationActivity with the picture chosen, or null if none was.
    @JvmStatic
    fun onFilePickerResult(result: String?) {
        synchronized(filePickerLock) {
            filePickerPath = result
            filePickerDone = true
            filePickerLock.notifyAll()
        }
    }

    // Blocking call. Load image from file and crop/resize it to fit in width x height.
    @Suppress("unused")
    @Keep
    @JvmStatic
    fun loadImageFromFile(uri: String?, width: Int, height: Int): Bitmap? {
        val context = CitraApplication.appContext
        val request = ImageRequest.Builder(context)
            .data(uri)
            .size(width, height)
            .allowHardware(false)
            .build()
        return context.imageLoader.executeBlocking(request).drawable?.toBitmap(
            width,
            height,
            Bitmap.Config.ARGB_8888
        )
    }
}
