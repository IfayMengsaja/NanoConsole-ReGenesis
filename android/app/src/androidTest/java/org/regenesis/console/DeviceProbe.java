// SPDX-License-Identifier: GPL-2.0-or-later
package org.regenesis.console;

import android.app.Activity;
import android.app.Instrumentation;
import android.content.Context;
import android.graphics.Bitmap;
import android.os.Bundle;
import android.os.Debug;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.IOException;

/** Runs on an actual Android device, not a host mock. No commercial ROM or user save is used. */
public final class DeviceProbe extends Instrumentation {
    private static final int GREEN = 0xff00fb00, RED = 0xffff0000;
    @Override public void onCreate(Bundle args) {
        super.onCreate(args);
        start();
    }
    private static void check(boolean value, String message) {
        if (!value) throw new IllegalStateException(message);
    }
    private static void phase(int buttons, int expected, Bitmap bitmap, int[] pixels, short[] pcm) {
        int audioFrames=0;
        for (int i=0; i<180; i++) {
            check(NativeBridge.frame(buttons), "retro_run failed at frame "+i);
            int count=NativeBridge.audio(pcm);
            check(count>=0 && count<=pcm.length && (count%2)==0, "Invalid stereo PCM count");
            if(count>0) audioFrames++;
        }
        check(NativeBridge.width()==240 && NativeBridge.height()==160, "Unexpected geometry");
        check(NativeBridge.videoBitmap(bitmap), "JNI Bitmap copy failed");
        bitmap.getPixels(pixels,0,240,0,0,240,160);
        for (int i=0;i<pixels.length;i++) {
            if (pixels[i]!=expected) throw new IllegalStateException("Bitmap mismatch at "+i+
                ": expected "+Integer.toHexString(expected)+", actual "+Integer.toHexString(pixels[i]));
        }
        check(audioFrames>100, "Missing PCM callbacks");
    }
    private static void open(File lib, File rom, File saves) {
        String err=NativeBridge.open(lib.getAbsolutePath(),rom.getAbsolutePath(),saves.getAbsolutePath());
        check(err==null, "Native session failed: "+err);
        check(NativeBridge.fps()>59 && NativeBridge.fps()<61, "Unexpected GBA timing");
        check(NativeBridge.rate()>=8000 && NativeBridge.rate()<=192000, "Invalid audio rate");
    }
    private static void clean(File f) {
        if(f==null) return;
        File[] files=f.listFiles();
        if(files!=null) for(File child:files) clean(child);
        f.delete();
    }
    @Override public void onStart() {
        Bundle result=new Bundle();
        int code=Activity.RESULT_CANCELED;
        File work=null;
        Bitmap bitmap=null;
        try {
            Context target=getTargetContext();
            File lib=new File(target.getApplicationInfo().nativeLibraryDir,"libmgba_libretro.so");
            check(lib.isFile(),"mGBA not packaged");
            work=File.createTempFile("device-probe-",".tmp",target.getCacheDir());
            check(work.delete() && work.mkdir(),"Cannot create isolated test directory");
            File rom=new File(work,"color_probe.gba"), saves=new File(work,"saves");
            check(saves.mkdir(),"Cannot create test save directory");
            try(InputStream in=getContext().getAssets().open("color_probe.gba");
                FileOutputStream out=new FileOutputStream(rom)) {
                byte[] buf=new byte[8192]; int n; long size=0;
                while((n=in.read(buf))!=-1) {
                    size+=n;
                    if(size>524288) throw new IOException("Unexpected test ROM size");
                    out.write(buf,0,n);
                }
                check(size==524288,"Incomplete test ROM");
            }
            check(NativeBridge.cacheBudget(1024,false)>0,"Rust/JNI cache policy failed");
            bitmap=Bitmap.createBitmap(240,160,Bitmap.Config.ARGB_8888);
            int[] pixels=new int[38400]; short[] pcm=new short[16384];
            open(lib,rom,saves);
            phase(0,GREEN,bitmap,pixels,pcm);
            phase(1<<8,RED,bitmap,pixels,pcm);
            phase(0,GREEN,bitmap,pixels,pcm);
            check(NativeBridge.save(),"Save failed");
            NativeBridge.close();
            open(lib,rom,saves);
            phase(0,GREEN,bitmap,pixels,pcm);
            check(NativeBridge.save(),"Reopened save failed");
            NativeBridge.close();
            result.putString("stream","RG_DEVICE_PROBE_PASS: 720 frames, JNI Bitmap, input, PCM, reopen. Snapshot PSS KiB="+Debug.getPss()+"\n");
            code=Activity.RESULT_OK;
        } catch(Throwable e) {
            result.putString("stream","RG_DEVICE_PROBE_FAIL: "+android.util.Log.getStackTraceString(e)+"\n");
        } finally {
            try { NativeBridge.close(); } catch(Throwable e) {
                result.putString("stream","RG_DEVICE_PROBE_FAIL: cleanup: "+e+"\n");
                code=Activity.RESULT_CANCELED;
            }
            if(bitmap!=null) bitmap.recycle();
            clean(work);
            finish(code,result);
        }
    }
}
