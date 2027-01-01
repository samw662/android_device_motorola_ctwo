package org.lineageos.ctwo.energy;

final class DisplayPolicy {
    // Zero releases our request. Do not overwrite the user's preferred refresh rate.
    static float maxRate(int profile) {
        return profile == 1 || profile == 2 ? 60f : 0f;
    }

    static float brightness(int profile, boolean plugged, boolean nativeSaver) {
        if (plugged || !nativeSaver) return 1f;
        return profile == 1 ? 0.85f : profile == 2 ? 0.65f : 1f;
    }
}
