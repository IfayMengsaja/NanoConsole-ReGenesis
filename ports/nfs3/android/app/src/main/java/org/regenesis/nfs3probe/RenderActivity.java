// SPDX-License-Identifier: GPL-2.0-or-later
package org.regenesis.nfs3probe;
import android.app.Activity;
import android.os.Bundle;
import android.os.Debug;
import android.os.SystemClock;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Button;
import android.widget.FrameLayout;
import android.graphics.Color;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicBoolean;

public final class RenderActivity extends Activity implements SurfaceHolder.Callback,
        AndroidInputBridge.Sink, TouchControlsView.Sink {
    static { System.loadLibrary("nfs3window"); }
    private static native boolean nativeStart(Surface surface,int w,int h);
    private static native boolean nativeFrame(float seconds);
    private static native void nativeStop();
    private static native void nativeSetKey(int dik,boolean down);
    private static native void nativeSetPad(int slot,boolean connected,int lx,int ly,int rx,int ry,int l2,int r2,int buttons);
    private static native void nativeSetTouchPad(boolean connected,int lx,int ly,int l2,int r2,int buttons);
    private static native void nativeClearInput();
    private static native boolean nativeAudioTest();
    private static native void nativeAudioStop();
    private static final ExecutorService worker=Executors.newSingleThreadExecutor();
    private final ExecutorService audioWorker=Executors.newSingleThreadExecutor();
    private volatile boolean audioBusy;
    private final AndroidInputBridge input=new AndroidInputBridge(this,this);
    private AtomicBoolean cancel;
    private Surface current;
    private boolean resumed;
    private TextView status;
    private TouchControlsView controls;
    private int width=960,height=540;
    @Override public void onCreate(Bundle state){
        super.onCreate(state);
        LinearLayout root=new LinearLayout(this);root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(Color.rgb(16,26,41));
        status=new TextView(this);status.setTextColor(Color.WHITE);status.setPadding(20,12,20,12);
        status.setText("ReGenesis | GLES3 + Rust input probe | touch / gamepad supported");
        root.addView(status);
        FrameLayout stage=new FrameLayout(this);
        SurfaceView view=new SurfaceView(this);view.setFocusable(true);view.getHolder().addCallback(this);
        stage.addView(view,new FrameLayout.LayoutParams(-1,-1));
        controls=new TouchControlsView(this,this);
        stage.addView(controls,new FrameLayout.LayoutParams(-1,-1));
        root.addView(stage,new LinearLayout.LayoutParams(-1,0,1));
        Button quality=new Button(this);quality.setText("Switch 540p / 720p");
        quality.setOnClickListener(v->{width=width==960?1280:960;height=width==960?540:720;restart();});
        root.addView(quality);
        Button audio=new Button(this);audio.setText("Test AAudio · 440 Hz");
        audio.setOnClickListener(v->startAudioProbe());root.addView(audio);
        setContentView(root);
    }
    @Override public void onKey(int dik,boolean down){nativeSetKey(dik,down);}
    @Override public void onPad(int slot,AndroidInputBridge.Pad p){
        nativeSetPad(slot,p.connected,p.lx,p.ly,p.rx,p.ry,p.l2,p.r2,p.buttons);
    }
    @Override public void onClear(){nativeClearInput();}
    @Override public void onTouchPad(boolean connected,int lx,int ly,int l2,int r2,int buttons){
        nativeSetTouchPad(connected,lx,ly,l2,r2,buttons);
    }
    @Override public boolean onKeyDown(int code,android.view.KeyEvent event){
        return input.onKeyDown(event)||super.onKeyDown(code,event);
    }
    @Override public boolean onKeyUp(int code,android.view.KeyEvent event){
        return input.onKeyUp(event)||super.onKeyUp(code,event);
    }
    @Override public boolean onGenericMotionEvent(android.view.MotionEvent event){
        return input.onGenericMotionEvent(event)||super.onGenericMotionEvent(event);
    }
    private void startAudioProbe(){
        if(audioBusy)return;
        audioBusy=true;status.setText("Opening AAudio and playing a short 440 Hz test tone…");
        audioWorker.execute(()->{
            boolean ok=false;
            try{ok=nativeAudioTest();}catch(Throwable ignored){}
            final boolean passed=ok;
            runOnUiThread(()->{
                audioBusy=false;
                if(!isFinishing())status.setText(passed
                    ?"AAudio probe passed · stereo PCM · 44.1 kHz · queue drained"
                    :"AAudio probe failed · check device support and logcat");
            });
        });
    }
    private void stopAudioAsync(){
        try{audioWorker.execute(RenderActivity::nativeAudioStop);}catch(java.util.concurrent.RejectedExecutionException ignored){}
    }
    private void stopSession(){if(cancel!=null){cancel.set(true);cancel=null;}}
    private void report(AtomicBoolean token,String s){
        runOnUiThread(()->{if(cancel==token&&!token.get()&&!isFinishing())status.setText(s);});
    }
    private void restart(){
        stopSession();
        if(!resumed||current==null||!current.isValid())return;
        final Surface surface=current;final int w=width,h=height;
        AtomicBoolean token=new AtomicBoolean();cancel=token;
        status.setText("Opening native EGL window "+w+" × "+h);
        worker.execute(()->{
            if(token.get()||!surface.isValid())return;
            try{
                if(!nativeStart(surface,w,h)){report(token,"EGL initialization failed; reopen surface to retry.");return;}
                long start=SystemClock.elapsedRealtimeNanos(),window=start,next=start;
                int frames=0;
                while(!token.get()&&surface.isValid()){
                    long now=SystemClock.elapsedRealtimeNanos();
                    if(!nativeFrame((now-start)/1_000_000_000f)){report(token,"EGL present failed; reopen surface to retry.");break;}
                    frames++;now=SystemClock.elapsedRealtimeNanos();
                    if(now-window>=2_000_000_000L){
                        double fps=frames*1e9/(now-window);
                        Debug.MemoryInfo memory=new Debug.MemoryInfo();Debug.getMemoryInfo(memory);
                        report(token,String.format(java.util.Locale.US,"GLES3 | %dx%d | %.1f submissions/s | PSS %.1f MiB | input native",w,h,fps,memory.getTotalPss()/1024.0));
                        frames=0;window=now;
                    }
                    next+=33_333_333L;if(now>next+33_333_333L)next=now;
                    while(!token.get()&&SystemClock.elapsedRealtimeNanos()<next)SystemClock.sleep(2);
                }
            }finally{nativeStop();}
        });
    }
    @Override protected void onResume(){
        super.onResume();resumed=true;input.onResume();
        if(controls!=null)controls.clear(); // keep the virtual first pad enumerated while idle
        restart();
    }
    @Override protected void onPause(){
        resumed=false;stopSession();stopAudioAsync();if(controls!=null)controls.clear();input.onPause();nativeClearInput();super.onPause();
    }
    @Override public void surfaceCreated(SurfaceHolder holder){
        current=holder.getSurface();if(controls!=null)controls.clear();restart();
    }
    @Override public void surfaceChanged(SurfaceHolder holder,int format,int w,int h){current=holder.getSurface();restart();}
    @Override public void surfaceDestroyed(SurfaceHolder holder){current=null;stopSession();nativeClearInput();}
    @Override protected void onDestroy(){stopSession();stopAudioAsync();audioWorker.shutdown();input.close();current=null;super.onDestroy();}
}
