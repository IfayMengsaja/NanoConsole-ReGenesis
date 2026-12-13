// SPDX-License-Identifier: GPL-2.0-or-later
package org.regenesis.console;

import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;

/** Drain a single reused PCM buffer using a nonblocking sink; no silent frame dropping. */
final class AudioPump {
    interface Sink { int write(short[] data, int offset, int count); }
    static final long TIMEOUT_NS = 250_000_000L;
    static final String STALL = "Audio sink stalled";
    static boolean drain(short[] data, int count, Sink sink, BooleanSupplier cancelled,
                         LongSupplier clock, Runnable wait) throws IOException {
        if (count < 0 || count > data.length || (count & 1) != 0) throw new IOException("Invalid stereo PCM count");
        int offset = 0;
        long progress = clock.getAsLong();
        while (offset < count) {
            if (cancelled.getAsBoolean()) return false;
            int n = sink.write(data, offset, count - offset);
            if (n < 0 || n > count - offset || (n & 1) != 0) throw new IOException("Invalid audio write: " + n);
            if (n > 0) { offset += n; progress = clock.getAsLong(); }
            else {
                if (clock.getAsLong() - progress >= TIMEOUT_NS) throw new IOException(STALL);
                wait.run();
            }
        }
        return true;
    }
    private AudioPump() {}
}
