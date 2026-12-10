// SPDX-License-Identifier: GPL-2.0-or-later
package org.regenesis.console;

/** Monotonic frame deadlines. Never skip emulated frames or run a catch-up burst after a stall. */
final class PlaybackClock {
    private final long period;
    private long deadline, stalls;
    PlaybackClock(double fps, long now) {
        if (!Double.isFinite(fps) || fps < 10 || fps > 240) throw new IllegalArgumentException("Invalid FPS");
        period = Math.round(1_000_000_000.0 / fps);
        reset(now);
    }
    void reset(long now) { deadline = now; }
    long next(long now) {
        deadline += period;
        // Preserve ordinary small phase errors; do not accumulate overdue frames.
        if (now - deadline >= period) { stalls++; deadline = now + period; }
        return Math.max(0, deadline - now);
    }
    long remaining(long now) { return Math.max(0, deadline - now); }
    long stalls() { return stalls; }
}
