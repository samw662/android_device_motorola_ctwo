package org.lineageos.ctwo.energy;

/** Input events run on the main thread. The idle vote never changes Android's saver. */
final class RestPolicy {
    static final long GRACE_MS = 15_000;

    static boolean eligible(
            int profile,
            boolean enabled,
            boolean plugged,
            boolean interactive,
            boolean audioNormal) {
        return profile == 0 && enabled && !plugged && !interactive && audioNormal;
    }

    static int vote(int profile, boolean eligible, boolean graceExpired) {
        if (profile < 0 || profile > 2) throw new IllegalArgumentException();
        return profile == 0 && eligible && graceExpired ? 1 : profile;
    }
}
