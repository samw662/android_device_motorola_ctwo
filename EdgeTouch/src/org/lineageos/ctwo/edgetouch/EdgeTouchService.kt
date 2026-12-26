/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.ctwo.edgetouch

import android.app.Service
import android.content.Intent
import android.content.SharedPreferences
import android.hardware.Sensor
import android.hardware.SensorEvent
import android.hardware.SensorEventListener
import android.hardware.SensorManager
import android.os.Handler
import android.os.IBinder
import android.os.Looper
import android.util.Log
import androidx.preference.PreferenceManager

/**
 * Tracks whether the phone lies flat (Motorola Flat Up / Flat Down sensors) and switches the
 * edge strip: table width while flat, hand width once it has been off the table for a moment.
 */
class EdgeTouchService : Service() {
    private val handler = Handler(Looper.getMainLooper())
    private lateinit var sensorManager: SensorManager
    private var flatUp = false
    private var flatDown = false

    private val goHeld = Runnable {
        EdgeController.isFlat = false
        EdgeController.apply(this)
    }

    private val listener =
        object : SensorEventListener {
            override fun onSensorChanged(event: SensorEvent) {
                val on = event.values[0] != 0f
                when (event.sensor.type) {
                    SENSOR_TYPE_MMI_FLAT_UP -> flatUp = on
                    SENSOR_TYPE_MMI_FLAT_DOWN -> flatDown = on
                }
                onFlatChanged(flatUp || flatDown)
            }

            override fun onAccuracyChanged(sensor: Sensor, accuracy: Int) {}
        }

    private val prefsListener =
        SharedPreferences.OnSharedPreferenceChangeListener { _, _ -> EdgeController.apply(this) }

    override fun onCreate() {
        super.onCreate()
        sensorManager = getSystemService(SensorManager::class.java)
        var registered = 0
        for (type in intArrayOf(SENSOR_TYPE_MMI_FLAT_UP, SENSOR_TYPE_MMI_FLAT_DOWN)) {
            val sensor = sensorManager.getDefaultSensor(type, true)
            if (sensor == null) {
                Log.w(TAG, "Sensor $type not found")
                continue
            }
            if (sensorManager.registerListener(listener, sensor, SensorManager.SENSOR_DELAY_NORMAL))
                registered++
        }
        // Without flat sensors there is no way to tell the table from the hand: use the hand width.
        EdgeController.isFlat = false
        PreferenceManager.getDefaultSharedPreferences(this)
            .registerOnSharedPreferenceChangeListener(prefsListener)
        EdgeController.apply(this)
        // init hands the node to system at sys.boot_completed: retry in case we started first.
        handler.postDelayed({ EdgeController.apply(this) }, 5000)
        Log.i(TAG, "Started, $registered flat sensors")
    }

    private fun onFlatChanged(flat: Boolean) {
        handler.removeCallbacks(goHeld)
        if (flat) {
            if (!EdgeController.isFlat) {
                EdgeController.isFlat = true
                EdgeController.apply(this)
            }
        } else if (EdgeController.isFlat) {
            // Keep the table width while the phone settles in the hand.
            handler.postDelayed(goHeld, EdgeController.heldDelayMs(this))
        }
    }

    override fun onDestroy() {
        handler.removeCallbacks(goHeld)
        sensorManager.unregisterListener(listener)
        PreferenceManager.getDefaultSharedPreferences(this)
            .unregisterOnSharedPreferenceChangeListener(prefsListener)
        super.onDestroy()
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int) = START_STICKY

    override fun onBind(intent: Intent?): IBinder? = null

    companion object {
        private const val TAG = "EdgeTouch"
        const val SENSOR_TYPE_MMI_FLAT_UP = 65537
        const val SENSOR_TYPE_MMI_FLAT_DOWN = 65538
    }
}
