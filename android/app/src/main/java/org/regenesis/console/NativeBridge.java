// SPDX-License-Identifier: GPL-2.0-or-later
package org.regenesis.console;
final class NativeBridge {
    static { System.loadLibrary("regenesis"); }
    static native String open(String core,String rom,String saves);
    static native String openDoom(String core,String rom,String saves,boolean mapped);
    static native boolean frame(int buttons);
    static native int width(); static native int height();
    static native double fps(); static native int rate();
    static native boolean videoBitmap(android.graphics.Bitmap bitmap);
    static native void telemetryReset();
    static native void telemetryFrame(long us,int fps);
    static native long[] telemetryWindow(int total,int avail,int pss,int thermal,int fps,boolean low);
    static native int video(int[] pixels); static native int audio(short[] samples);
    static native boolean save(); static native void close();
    static native byte[] gowProfile(byte[] source,int preset);
    static native int cacheBudget(long mib,boolean low);
}
