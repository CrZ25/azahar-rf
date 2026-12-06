// Copyright Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

package org.citra.citra_emu.utils

import android.app.Activity
import android.content.Context
import android.os.Build
import java.io.File
import org.citra.citra_emu.BuildConfig
import org.citra.citra_emu.NativeLibrary

/**
 * The app's built-in mods: patches that come in the APK (assets/bundled_mods, one folder a title
 * and one a mod in it: mod.ini and, for most, code.ips). They are unpacked to the app's own storage
 * for the core, which puts the ones ticked for a game on its Mods screen into the game when it
 * starts, if they fit the game's version (FileSys::BundledMods). The game's setting names them
 * joined by '+' ("fps60+freecam"): at most one frame-rate mod, and any add-ons.
 */
object BundledMods {
    private const val ASSETS = "bundled_mods"

    data class Mod(
        /** The folder's name: what the game's settings keep as its choice */
        val id: String,
        val name: String,
        /** The frame rate it gives */
        val fps: Int,
        /** The emulated display's rate it needs, in multiples of 60 Hz */
        val refresh: Int,
        /** Which release of the game it is for */
        val version: String,
        val description: String,
        /**
         * An add-on (the free camera): ticked on its own, with or without a frame-rate mod. The
         * others are frame-rate mods, of which a game has one at a time.
         */
        val addon: Boolean,
        /** Whose work or research it builds on, shown with it */
        val credit: String
    )

    /**
     * Unpacks the mods (again only after the app is installed or updated) and tells the core where.
     * The stamp is the version code and the install's time: a build installed over another with the
     * same version code brings its own mods too.
     */
    fun install(context: Context) {
        val root = File(context.filesDir, ASSETS)
        val stamp = File(root, ".version")
        val installed = try {
            context.packageManager.getPackageInfo(context.packageName, 0).lastUpdateTime
        } catch (_: Exception) {
            0L
        }
        val version = "${BuildConfig.VERSION_CODE}/$installed"
        try {
            if (!stamp.exists() || stamp.readText() != version) {
                root.deleteRecursively()
                copyAssets(context, ASSETS, root)
                root.mkdirs()
                stamp.writeText(version)
            }
        } catch (e: Exception) {
            Log.error("[BundledMods] Could not unpack the built-in mods: ${e.message}")
        }
        NativeLibrary.setBundledModsRoot(root.absolutePath)
    }

    private fun copyAssets(context: Context, path: String, to: File) {
        val children = context.assets.list(path) ?: return
        if (children.isEmpty()) {
            to.parentFile?.mkdirs()
            context.assets.open(path).use { input ->
                to.outputStream().use { output -> input.copyTo(output) }
            }
            return
        }
        to.mkdirs()
        for (child in children) {
            copyAssets(context, "$path/$child", File(to, child))
        }
    }

    /** The mods there are for a game, slowest frame rate first */
    fun modsFor(context: Context, titleId: Long): List<Mod> {
        val dir = "$ASSETS/${String.format("%016X", titleId)}"
        val ids = try {
            context.assets.list(dir) ?: emptyArray()
        } catch (_: Exception) {
            emptyArray()
        }
        return ids.mapNotNull { id -> read(context, "$dir/$id/mod.ini", id) }.sortedBy { it.fps }
    }

    /** The mods chosen for a game (gameId: 16 hex digits; value: the setting's, "fps60+freecam") */
    fun chosen(context: Context, gameId: String?, value: String): List<Mod> {
        if (gameId.isNullOrEmpty()) {
            return emptyList()
        }
        return value.split('+').filter { it.isNotEmpty() }.mapNotNull { id ->
            read(context, "$ASSETS/${gameId.uppercase()}/$id/mod.ini", id)
        }
    }

    private fun read(context: Context, path: String, id: String): Mod? {
        val values = try {
            context.assets.open(path).bufferedReader().readLines()
                .map { it.substringBefore(';').substringBefore('#') }
                .filter { it.contains('=') }
                .associate { it.substringBefore('=').trim() to it.substringAfter('=').trim() }
        } catch (_: Exception) {
            return null
        }
        return Mod(
            id = id,
            name = values["name"] ?: id,
            fps = values["fps"]?.toIntOrNull() ?: 60,
            refresh = values["refresh"]?.toIntOrNull()?.coerceIn(1, 2) ?: 1,
            version = values["version"] ?: "",
            description = values["description"] ?: "",
            addon = (values["addon"] ?: "0") != "0",
            credit = values["credit"] ?: ""
        )
    }

    /** Whether this screen can refresh at 120 Hz (what a mod with refresh 2 needs to be seen) */
    fun screenDoes120Hz(activity: Activity): Boolean {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.R) {
            return false
        }
        val modes = activity.display?.supportedModes ?: return false
        return modes.any { it.refreshRate >= 119f }
    }
}
