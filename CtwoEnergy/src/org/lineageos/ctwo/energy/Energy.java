package org.lineageos.ctwo.energy;

import android.app.Application;
import android.content.*;
import android.hardware.display.DisplayManager;
import android.media.AudioManager;
import android.os.*;
import android.provider.Settings;
import android.util.Log;
import android.view.Display;
import android.widget.Toast;

import java.util.ArrayList;

public class Energy extends Application {
    static final int[] NAMES = {R.string.normal, R.string.smart, R.string.extreme};
    static final String VOTE = "sys.ctwo.fmax";
    final ArrayList<Runnable> listeners = new ArrayList<>();
    final Handler handler = new Handler(Looper.getMainLooper());
    PowerManager power;
    SharedPreferences prefs;
    int active, whileCharging;
    boolean plugged;
    // The optional device helper initializes the request before Android starts.
    final boolean hasFmax = SystemProperties.getInt(VOTE, -1) >= 0;

    static final String REST = "rest_cpu";
    private AudioManager audio;
    private boolean armed, elapsed;
    private final Runnable restReady =
            () -> {
                elapsed = true;
                refreshVote();
            };

    private void refreshVote() {
        if (!hasFmax) return;
        boolean normalAudio = false;
        try {
            normalAudio = audio != null && audio.getMode() == AudioManager.MODE_NORMAL;
        } catch (RuntimeException e) {
            Log.w("CtwoEnergy", "Audio state unavailable", e);
        }
        boolean eligible =
                RestPolicy.eligible(
                        active,
                        prefs.getBoolean(REST, true),
                        plugged,
                        power.isInteractive(),
                        normalAudio);
        if (!eligible) {
            handler.removeCallbacks(restReady);
            armed = elapsed = false;
        } else if (!armed) {
            // Handler uses uptime. Do not wake a suspended phone to change a limit.
            armed = handler.postDelayed(restReady, RestPolicy.GRACE_MS);
        }
        publishVote(RestPolicy.vote(active, eligible, elapsed));
    }

    void setRestEnabled(boolean enabled) {
        prefs.edit().putBoolean(REST, enabled).apply();
        refreshVote();
    }

    private void publishVote(int vote) {
        try {
            if (SystemProperties.getInt(VOTE, -1) != vote) {
                SystemProperties.set(VOTE, Integer.toString(vote));
            }
        } catch (RuntimeException e) {
            Log.e("CtwoEnergy", "Cannot publish CPU vote", e);
        }
    }

    @Override
    public void onCreate() {
        super.onCreate();
        prefs = createDeviceProtectedStorageContext().getSharedPreferences("energy", MODE_PRIVATE);
        power = getSystemService(PowerManager.class);
        if (UserHandle.myUserId() != UserHandle.USER_SYSTEM) return;
        plugged = connected();
        if (hasFmax && plugged) whileCharging = SystemProperties.getInt("sys.ctwo.charging", 0);
        IntentFilter events = new IntentFilter(PowerManager.ACTION_POWER_SAVE_MODE_CHANGED);
        // Only subscribe to power transitions, not every level or temperature update.
        if (hasFmax) {
            events.addAction(Intent.ACTION_SCREEN_ON);
            events.addAction(Intent.ACTION_SCREEN_OFF);
        }
        events.addAction(Intent.ACTION_POWER_CONNECTED);

        events.addAction(Intent.ACTION_POWER_DISCONNECTED);
        events.addAction(Intent.ACTION_LOCKED_BOOT_COMPLETED);
        events.addAction(Intent.ACTION_BOOT_COMPLETED);
        events.addAction(Intent.ACTION_USER_UNLOCKED);
        registerReceiver(
                new BroadcastReceiver() {
                    public void onReceive(Context c, Intent intent) {
                        if (Intent.ACTION_SCREEN_ON.equals(intent.getAction())
                                || Intent.ACTION_SCREEN_OFF.equals(intent.getAction())) {
                            refreshVote();
                            return;
                        }
                        if (Intent.ACTION_BOOT_COMPLETED.equals(intent.getAction())
                                || Intent.ACTION_USER_UNLOCKED.equals(intent.getAction()))
                            handler.postDelayed(Energy.this::addTileOnce, 1500);
                        sync();
                    }
                },
                events);
        if (hasFmax) {
            try {
                audio = getSystemService(AudioManager.class);
                audio.addOnModeChangedListener(getMainExecutor(), mode -> refreshVote());
            } catch (RuntimeException e) {
                audio = null;
                Log.w("CtwoEnergy", "Idle CPU vote disabled without call monitoring", e);
            }
        }
        sync();
    }

    private boolean connected() {
        Intent battery = registerReceiver(null, new IntentFilter(Intent.ACTION_BATTERY_CHANGED));
        return battery != null && battery.getIntExtra(BatteryManager.EXTRA_PLUGGED, 0) != 0;
    }

    private void addTileOnce() {
        if (prefs.getBoolean("tileAdded", false)) return;
        String key = "sysui_qs_tiles";
        String tiles = Settings.Secure.getString(getContentResolver(), key);
        ComponentName component = new ComponentName(this, EnergyTile.class);
        if (tiles == null || tiles.isEmpty()) return;
        if (tiles.contains(getPackageName())) {
            prefs.edit().putBoolean("tileAdded", true).apply();
            return;
        }
        try {
            com.android.internal.statusbar.IStatusBarService.Stub.asInterface(
                            ServiceManager.getService(Context.STATUS_BAR_SERVICE))
                    .addTile(component);
        } catch (RemoteException | RuntimeException e) {
            Log.w("CtwoEnergy", "Cannot add quick setting", e);
        }
        handler.postDelayed(
                () -> {
                    String current = Settings.Secure.getString(getContentResolver(), key);
                    if (current != null && current.contains(getPackageName()))
                        prefs.edit().putBoolean("tileAdded", true).apply();
                },
                2000);
    }

    void choose(int target) {
        if (UserHandle.myUserId() != UserHandle.USER_SYSTEM || target < 0 || target > 2) return;
        if (connected()) {
            plugged = true;
            whileCharging = target;
            try {
                if (hasFmax) SystemProperties.set("sys.ctwo.charging", Integer.toString(target));
            } catch (RuntimeException e) {
                Log.e("CtwoEnergy", "Cannot remember charging profile", e);
            }
        } else {
            if (power.isPowerSaveMode() != (target != 0)
                    && !power.setPowerSaveModeEnabled(target != 0)) {
                Toast.makeText(this, R.string.failed, Toast.LENGTH_SHORT).show();
                return;
            }
        }
        if (target > 0) prefs.edit().putInt("level", target).apply();
        sync();
    }

    void sync() {
        try {
            update();
        } catch (RuntimeException e) {
            Log.e("CtwoEnergy", "Cannot synchronize profile", e);
        }
    }

    private void applyDisplay(boolean nativeSaver) {
        try {
            getSystemService(DisplayManager.class)
                    .requestMaxRefreshRate(Display.DEFAULT_DISPLAY, DisplayPolicy.maxRate(active));
            float factor = DisplayPolicy.brightness(active, plugged, nativeSaver);
            if (factor == 1f) return;
            BatterySaverPolicyConfig policy = power.getFullPowerSavePolicy();
            if (!policy.getEnableAdjustBrightness()
                    || policy.getAdjustBrightnessFactor() != factor) {
                power.setFullPowerSavePolicy(
                        new BatterySaverPolicyConfig.Builder(policy)
                                .setEnableAdjustBrightness(true)
                                .setAdjustBrightnessFactor(factor)
                                .build());
            }
        } catch (RuntimeException e) {
            Log.w("CtwoEnergy", "Unable to apply display policy", e);
        }
    }

    private void update() {
        if (UserHandle.myUserId() != UserHandle.USER_SYSTEM) return;
        boolean now = connected();
        if (plugged && !now && whileCharging != 0) {
            whileCharging = 0;
            if (hasFmax) SystemProperties.set("sys.ctwo.charging", "0");
            if (!power.setPowerSaveModeEnabled(true))
                handler.postDelayed(
                        () -> {
                            if (!connected() && !power.isPowerSaveMode())
                                power.setPowerSaveModeEnabled(true);
                        },
                        500);
        }
        plugged = now;
        boolean nativeSaver = power.isPowerSaveMode();
        int profile = plugged ? whileCharging : (nativeSaver ? prefs.getInt("level", 1) : 0);
        if (profile < 0 || profile > 2) profile = 0;
        active = profile;
        refreshVote();
        applyDisplay(nativeSaver);
        Log.i("CtwoEnergy", "profile=" + active + " plugged=" + plugged + " native=" + nativeSaver);
        for (Runnable r : new ArrayList<>(listeners)) r.run();
    }
}
