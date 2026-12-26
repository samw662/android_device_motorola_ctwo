/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.ctwo.edgetouch

import android.content.Context
import android.hardware.display.DisplayManager
import android.util.Log
import android.view.Display
import androidx.preference.PreferenceManager
import java.io.File

/**
 * Writes the edge rejection strip to the touchscreen_mmi node.
 *
 * Node format: write "<left> <right>" in touch units, read "<left> <right> <max_x>".
 * The app works in screen pixels and converts with max_x / natural display width.
 */
object EdgeController {
    private const val TAG = "EdgeTouch"
    private const val NODE = "/sys/class/touchscreen/primary/edge_reject"
    // goodix_ts on ctwo: X 0..19520 for 1220 px. Used until the driver reports max_x.
    private const val FALLBACK_SCALE = 16f

    const val KEY_TABLE_ENABLED = "table_enabled"
    const val KEY_TABLE_PX = "table_px"
    const val KEY_HELD_ENABLED = "held_enabled"
    const val KEY_HELD_PX = "held_px"
    const val KEY_HELD_DELAY = "held_delay_ms"

    @Volatile var isFlat = false
    @Volatile private var previewPx: Int? = null
    private var lastWritten: String? = null

    fun tablePx(context: Context): Int {
        val p = PreferenceManager.getDefaultSharedPreferences(context)
        return if (p.getBoolean(KEY_TABLE_ENABLED, true)) p.getInt(KEY_TABLE_PX, 40) else 0
    }

    fun heldPx(context: Context): Int {
        val p = PreferenceManager.getDefaultSharedPreferences(context)
        return if (p.getBoolean(KEY_HELD_ENABLED, false)) p.getInt(KEY_HELD_PX, 8) else 0
    }

    fun heldDelayMs(context: Context): Long =
        PreferenceManager.getDefaultSharedPreferences(context).getInt(KEY_HELD_DELAY, 2000).toLong()

    /** Width that should be active now, ignoring previews. */
    fun currentPx(context: Context): Int = if (isFlat) tablePx(context) else heldPx(context)

    /** Temporarily apply a width so it can be tried while adjusting it in settings. */
    fun startPreview(context: Context, px: Int) {
        previewPx = px
        write(context, px)
    }

    fun endPreview(context: Context) {
        previewPx = null
        apply(context)
    }

    @Synchronized
    fun apply(context: Context) {
        write(context, previewPx ?: currentPx(context))
    }

    @Synchronized
    private fun write(context: Context, px: Int) {
        val units = Math.round(px * scale(context))
        val value = "$units $units"
        if (value == lastWritten) return
        runCatching { File(NODE).writeText(value) }
            .onSuccess {
                lastWritten = value
                Log.i(TAG, "edge_reject <- $value ($px px, flat=$isFlat)")
            }
            .onFailure { Log.e(TAG, "Cannot write $NODE", it) }
    }

    private fun scale(context: Context): Float {
        val maxX = runCatching {
                File(NODE).readText().trim().split(Regex("\\s+")).getOrNull(2)?.toInt()
            }
            .getOrNull() ?: -1
        if (maxX <= 0) return FALLBACK_SCALE
        val display =
            context.getSystemService(DisplayManager::class.java).getDisplay(Display.DEFAULT_DISPLAY)
                ?: return FALLBACK_SCALE
        val mode = display.mode
        val naturalWidth = minOf(mode.physicalWidth, mode.physicalHeight)
        return if (naturalWidth > 0) maxX.toFloat() / naturalWidth else FALLBACK_SCALE
    }
}
