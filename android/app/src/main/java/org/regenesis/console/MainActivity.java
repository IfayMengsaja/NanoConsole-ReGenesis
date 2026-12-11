// SPDX-License-Identifier: GPL-2.0-or-later
package org.regenesis.console;
import android.app.*;
import android.os.*;
import android.content.*;
import android.content.res.Configuration;
import android.graphics.*;
import android.media.*;
import android.net.Uri;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.security.MessageDigest;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.locks.LockSupport;

public class MainActivity extends Activity {
    protected boolean isDoom(){return false;}
    private boolean doomMapped, finishAfterStop;
    private final AtomicInteger touch=new AtomicInteger(), keys=new AtomicInteger();
    private volatile boolean stop, paused, saveRequested;
    private Thread worker; private TextView status; private SurfaceView screen; private Button choose,demo,gow;
    private static final int PICK=41, GOW_READ=42, GOW_WRITE=43, MAX_ROM=64*1024*1024;
    private int fg,bg;
    private byte[] gowExport;
    private Uri gowSource;
    private boolean gowBusy;
    private int gowPreset;
    @Override public void onCreate(Bundle b){super.onCreate(b);
        boolean dark=(getResources().getConfiguration().uiMode&Configuration.UI_MODE_NIGHT_MASK)==Configuration.UI_MODE_NIGHT_YES;
        bg=Color.parseColor(dark?"#10151E":"#F0F4FA");fg=Color.parseColor(dark?"#F0F4FA":"#182B42");
        LinearLayout root=new LinearLayout(this);root.setOrientation(1);root.setPadding(12,12,12,12);root.setBackgroundColor(bg);
        TextView title=new TextView(this);title.setText(isDoom()?"DOOM • Native Alpha":"NanoConsole ReGenesis • v0.9 Alpha");title.setTextColor(fg);title.setTextSize(20);root.addView(title);
        status=new TextView(this);status.setTextColor(fg);status.setText(isDoom()?"Offline • IWAD asli / Freedoom • Save melalui menu game":"Offline • GBA / DOOM Native • port tambahan terpisah");root.addView(status);
        LinearLayout menu=new LinearLayout(this);root.addView(menu);choose=button(isDoom()?"Import IWAD":"Import GBA",()->{Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT);i.setType("*/*");i.addCategory(Intent.CATEGORY_OPENABLE);startActivityForResult(i,PICK);});
        demo=isDoom()?button("Mode",this::chooseDoomMode):button("Tes kontrol",()->start(null,true));menu.addView(choose,new LinearLayout.LayoutParams(0,-2,1));menu.addView(demo,new LinearLayout.LayoutParams(0,-2,1));
        if(!isDoom())menu.addView(button("Save",()->saveRequested=true));menu.addView(button("Stop",()->stop=true));
        if(!isDoom()){
        root.addView(button("DOOM Native • Alpha",this::launchDoom));
        gow=button("God of War I & II",this::showGow);root.addView(gow);
        root.addView(button("Need for Speed • port eksternal",this::showNfs));
        root.addView(button("Game tambahan • Doom / PS1 / MGS / TLOU / Bloodborne",this::showMoreGames));
        }
        screen=new SurfaceView(this);root.addView(screen,new LinearLayout.LayoutParams(-1,0,1));
        LinearLayout row=new LinearLayout(this);root.addView(row);for(int k:new int[]{6,4,5,7,0,8}){String[] names={"←","↑","↓","→",isDoom()?"Back":"B",isDoom()?"Use":"A"};int[] ids={6,4,5,7,0,8};for(int j=0;j<ids.length;j++)if(ids[j]==k)addControl(row,names[j],k);}
        LinearLayout row2=new LinearLayout(this);root.addView(row2);if(isDoom()){addControl(row2,"Fire",9);addControl(row2,"Run",1);addControl(row2,"Map",2);addControl(row2,"Menu",3);addControl(row2,"Prev",12);addControl(row2,"Next",13);}
        else{addControl(row2,"L",10);addControl(row2,"Select",2);addControl(row2,"Start",3);addControl(row2,"R",11);}
        root.setOnApplyWindowInsetsListener((v,insets)->{ v.setPadding(12+insets.getSystemWindowInsetLeft(),12+insets.getSystemWindowInsetTop(),12+insets.getSystemWindowInsetRight(),12+insets.getSystemWindowInsetBottom()); return insets; });
        row.setMotionEventSplittingEnabled(true);row2.setMotionEventSplittingEnabled(true);
        setContentView(root);root.requestApplyInsets();
        ActivityManager.MemoryInfo info=new ActivityManager.MemoryInfo();((ActivityManager)getSystemService(ACTIVITY_SERVICE)).getMemoryInfo(info);
        try{status.append("\nAnggaran cache: "+NativeBridge.cacheBudget(info.availMem/1048576,info.lowMemory)+" MiB (indikatif)");}catch(UnsatisfiedLinkError e){status.append("\nRuntime native tidak tersedia");choose.setEnabled(false);demo.setEnabled(false);}
    }
    private void launchDoom(){
        if(worker!=null&&worker.isAlive()||gowBusy){status.setText("Stop sesi aktif terlebih dahulu.");return;}
        File core=new File(getApplicationInfo().nativeLibraryDir,"libprboom_libretro.so");
        if(!core.isFile()){status.setText("Core DOOM tidak tersedia di build ini.");return;}
        startActivity(new Intent(this,DoomActivity.class));
    }
    private void chooseDoomMode(){
        if(worker!=null&&worker.isAlive())return;
        new AlertDialog.Builder(this).setTitle("DOOM • profil aset")
            .setSingleChoiceItems(new String[]{"Baseline (default)","Memory-mapped (eksperimental)"},doomMapped?1:0,(d,w)->{doomMapped=w==1;status.setText(doomMapped?"Memory-mapped • eksperimen":"Baseline • default");d.dismiss();})
            .setNegativeButton("Batal",null).show();
    }
    @Override public void onBackPressed(){
        if(isDoom()&&worker!=null&&worker.isAlive()){finishAfterStop=true;stop=true;status.setText("Menutup sesi DOOM…");return;}
        super.onBackPressed();
    }
    // Package IDs confirmed in the upstream Android build files; no game binary is embedded.
    private void showNfs(){
        if(worker!=null&&worker.isAlive()){new AlertDialog.Builder(this).setMessage("Stop sesi aktif terlebih dahulu.").setPositiveButton("OK",null).show();return;}
        final String[] names={"Underground", "Underground 2", "Most Wanted (PC port, bukan Unlimited)", "Carbon (PC port)"};
        final String[] packages={"com.nfsu1.androidevolved","com.nfsu2.androidevolved","com.nfsmw.androidevolved","com.nfscarbon.androidevolved"};
        String[] entries=names.clone();
        for(int i=0;i<entries.length;i++) entries[i]+=(getPackageManager().getLaunchIntentForPackage(packages[i])!=null?" • terdeteksi":" • belum terdeteksi");
        new AlertDialog.Builder(this).setTitle("Port NFS terpisah (Android 10+)").setItems(entries,(d,w)->{
            Intent launch=getPackageManager().getLaunchIntentForPackage(packages[w]);
            if(launch==null){new AlertDialog.Builder(this).setMessage("Port belum terpasang atau tidak dapat dibuka. Lihat docs/EXTERNAL_PORTS.md. Memerlukan APK upstream dan aset asli Anda.").setPositiveButton("OK",null).show();return;}
            try{startActivity(launch);}catch(ActivityNotFoundException|SecurityException e){status.setText("Port tidak dapat dibuka: "+e.getMessage());}
        }).setNegativeButton("Batal",null).show();
    }
    private Intent externalLaunch(String pkg){
        if(pkg.isEmpty())return null;
        Intent result=getPackageManager().getLaunchIntentForPackage(pkg);
        if(result==null&&pkg.equals("com.armsx3"))result=getPackageManager().getLaunchIntentForPackage("com.armsx3.play");
        return result;
    }
    private void showMoreGames(){
        if(worker!=null&&worker.isAlive()){
            new AlertDialog.Builder(this).setMessage("Stop sesi aktif terlebih dahulu.")
                .setPositiveButton("OK",null).show();
            return;
        }
        // Each entry is an independently installed Android port or emulator.
        // ReGenesis never bundles their code, APKs, game executables, BIOS or assets.
        final String[][] games={
            {"Bloodborne • Android (eksperimental, Adreno)", "com.ducvd89.bloodborne",
                "https://github.com/ducvd89/Bloodborne-Android",
                "Port Android native ARM64 AOT dan Vulkan. Gunakan dump PS4 1.09 milik sendiri. Adreno saja yang didukung untuk gameplay; Mali belum didukung. Untuk HP 4 GB, persiapkan kode di PC, bukan di HP. Mulai 360p/30 FPS dan nonaktifkan frame generation; profil percobaan, bukan jaminan kompatibilitas."},
            {"DOOM / Doom II / Final Doom • CookieDoom", "com.cookie.doom",
                "https://github.com/CanavarIT/CookieDoom",
                "Port Android Chocolate Doom. Mendukung WAD milik sendiri atau Freedoom. ReGenesis tidak menyertakan WAD komersial."},
            {"The Last of Us (2013) • PS3 / ARMSX3 (utama)", "com.armsx3",
                "https://github.com/ARMSX2/ARMSX3/releases",
                "Emulator PS3 ARM64 terpisah. Versi original PS3, bukan Remastered. Gunakan firmware resmi dan salinan game milik sendiri. Rilis 1.8.1 memiliki varian Android 11+, tetapi RAM 4 GB dan kompatibilitas GPU belum terbukti. Jangan memaksakan frame generation."},
            {"The Last of Us Remastered • Daedalus Android (alternatif)", "com.daedalus.tlou.remastered",
                "https://github.com/erickmendes22/tlou-remastered-android/releases",
                "Port Android ARM64/FEX/Vulkan. Memerlukan Android 11+, perangkat Vulkan dan dump PS4 yang didukung. Pengujian publik berfokus pada Snapdragon kelas atas; performa RAM 4 GB belum dijamin."},
            {"Metal Gear Solid 2 HD • Android ARM64", "jp.konami.mgs2hd.shield",
                "https://github.com/luisxl15/METAL-GEAR-SOLID-2-Sons-of-Liberty-for-Android/releases",
                "Static recompilation ARM32 ke ARM64. Memerlukan base.apk dan OBB dari salinan NVIDIA SHIELD milik sendiri. Membutuhkan sekitar 12 GB ruang bebas menurut README; masih beta."},
            {"Metal Gear Solid 1 • PS1 / DuckStation", "com.github.stenzek.duckstation",
                "https://play.google.com/store/apps/details?id=com.github.stenzek.duckstation",
                "MGS1 dimainkan melalui emulator PlayStation 1 terpisah. Tambahkan disc image milik sendiri dan dump BIOS PS1 milik sendiri di DuckStation."},
            {"Metal Gear Solid 3 HD Undub • alat PS3 saja", "",
                "https://github.com/kingjinxy/Metal-Gear-Solid-3-HD-Undub-PS3",
                "Repository yang diberikan adalah alat Python untuk membuat undub dari data PS3 US/Jepang, bukan APK atau port Android. Belum dapat diluncurkan dari ReGenesis."}
        };
        String[] labels=new String[games.length];
        for(int i=0;i<games.length;i++){
            Intent launch=externalLaunch(games[i][1]);
            labels[i]=games[i][0]+(launch!=null?" • terpasang":(games[i][1].isEmpty()?" • referensi saja":" • belum terpasang"));
        }
        new AlertDialog.Builder(this).setTitle("Game tambahan • aplikasi terpisah")
            .setItems(labels,(dialog,index)->{
                String[] game=games[index];
                Intent launch=externalLaunch(game[1]);
                if(launch!=null){
                    try{startActivity(launch);}
                    catch(ActivityNotFoundException|SecurityException e){
                        status.setText("Port tidak dapat dibuka: "+e.getMessage());
                    }
                    return;
                }
                new AlertDialog.Builder(this).setTitle(game[0])
                    .setMessage(game[3]+"\n\nSumber resmi: "+game[2])
                    .setNegativeButton("Tutup",null)
                    .setPositiveButton("Buka sumber",(d,w)->{
                        try{startActivity(new Intent(Intent.ACTION_VIEW,Uri.parse(game[2])));}
                        catch(ActivityNotFoundException|SecurityException e){
                            status.setText("Tidak dapat membuka sumber: "+e.getMessage());
                        }
                    }).show();
            }).setNegativeButton("Tutup",null).show();
    }
    private void showGow(){
        if(gowBusy)return;
        if(worker!=null&&worker.isAlive()){new AlertDialog.Builder(this).setMessage("Stop sesi aktif terlebih dahulu.").setPositiveButton("OK",null).show();return;}
        new AlertDialog.Builder(this).setTitle("God of War Collection • port eksternal")
            .setMessage("Memerlukan APK upstream yang sudah dipasang dan game milik Anda. Untuk HP 4 GB: Resolution 1x, FPS 30, VSync On, HD Textures Off. Fitur combat, audio, QTE dan save tidak diubah. ReGenesis tidak dapat mengatur renderer aplikasi lain atau menjamin FPS.")
            .setNegativeButton("Batal",null).setNeutralButton("Ekspor preset",(d,w)->pickGowOptions()).setPositiveButton("Buka port",(d,w)->{
                Intent launch=getPackageManager().getLaunchIntentForPackage("com.luisxl.gowcollection");
                if(launch==null){new AlertDialog.Builder(this).setMessage("Port God of War belum terpasang atau tidak dapat dibuka. Lihat docs/GOD_OF_WAR.md di source ReGenesis.").setPositiveButton("OK",null).show();return;}
                try{startActivity(launch);}catch(ActivityNotFoundException|SecurityException e){new AlertDialog.Builder(this).setMessage("Tidak dapat membuka port: "+e.getMessage()).setPositiveButton("OK",null).show();}
            }).show();
    }
    private void pickGowOptions(){
        new AlertDialog.Builder(this).setTitle("Preset God of War (uji manual)")
            .setItems(new String[]{"1x • 30 FPS • tekstur asli (awal)","2x • 30 FPS • tekstur asli (uji setelah stabil)"},(d,w)->{
                gowPreset=w;
                Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT);i.setType("*/*");i.addCategory(Intent.CATEGORY_OPENABLE);startActivityForResult(i,GOW_READ);
            }).setNegativeButton("Batal",null).show();
    }
    private void readGow(Uri src){
        gowBusy=true;gow.setEnabled(false);gowSource=src;final int preset=gowPreset;
        new Thread(()->{
            byte[] result=null;String error=null;
            try(InputStream in=getContentResolver().openInputStream(src);ByteArrayOutputStream out=new ByteArrayOutputStream()){
                if(in==null)throw new IOException("File tidak dapat dibaca");byte[] block=new byte[4096];int n;
                while((n=in.read(block))!=-1){if(out.size()+n>1024*1024)throw new IOException("Konfigurasi melebihi 1 MiB");out.write(block,0,n);}
                result=NativeBridge.gowProfile(out.toByteArray(),preset);if(result==null)throw new IOException("Konfigurasi tidak valid");
            }catch(Exception|LinkageError e){error=e.getMessage();}
            final byte[] bytes=result;final String problem=error;
            runOnUiThread(()->{
                if(isDestroyed()||isFinishing())return;
                if(bytes==null){gowBusy=false;gow.setEnabled(true);gowSource=null;status.setText("Gagal membuat preset: "+problem);return;}
                gowExport=bytes;Intent i=new Intent(Intent.ACTION_CREATE_DOCUMENT);i.addCategory(Intent.CATEGORY_OPENABLE);i.setType("application/octet-stream");i.putExtra(Intent.EXTRA_TITLE,preset==0?"vitart_options-low.ini":"vitart_options-balanced.ini");
                try{startActivityForResult(i,GOW_WRITE);}catch(ActivityNotFoundException e){gowExport=null;gowSource=null;gowBusy=false;gow.setEnabled(true);status.setText("File picker tidak tersedia");}
            });
        },"gow-profile-read").start();
    }
    private void writeGow(Uri dest){
        final byte[] bytes=gowExport;gowExport=null;
        if(bytes==null||dest.equals(gowSource)){gowBusy=false;gow.setEnabled(true);gowSource=null;status.setText("Ekspor dibatalkan: pilih file tujuan baru");return;}
        gowSource=null;
        new Thread(()->{
            String result="Preset diekspor. Terapkan secara manual setelah mencadangkan konfigurasi asli.";
            try(OutputStream out=getContentResolver().openOutputStream(dest,"wt")){if(out==null)throw new IOException("File tujuan tidak tersedia");out.write(bytes);}
            catch(Exception e){result="Ekspor gagal: "+e.getMessage();}
            final String msg=result;runOnUiThread(()->{if(!isDestroyed()&&!isFinishing()){gowBusy=false;gow.setEnabled(true);status.setText(msg);}});
        },"gow-profile-write").start();
    }
    private Button button(String s,Runnable r){Button b=new Button(this);b.setText(s);b.setOnClickListener(v->r.run());return b;}
    private void bit(AtomicInteger mask,int id,boolean down){int b=1<<id;mask.updateAndGet(x->down?x|b:x&~b);}
    private void addControl(LinearLayout row,String name,int id){Button b=new Button(this);b.setText(name);b.setAllCaps(false);b.setPadding(0,0,0,0);b.setMinWidth(0);b.setMinimumWidth(0);b.setOnTouchListener((v,e)->{int a=e.getActionMasked();if(a==MotionEvent.ACTION_DOWN){bit(touch,id,true);return true;}if(a==MotionEvent.ACTION_UP||a==MotionEvent.ACTION_CANCEL){bit(touch,id,false);if(a==MotionEvent.ACTION_UP)v.performClick();return true;}return true;});row.addView(b,new LinearLayout.LayoutParams(0,-2,1));}
    private int keyId(int k){switch(k){case KeyEvent.KEYCODE_DPAD_UP:return 4;case KeyEvent.KEYCODE_DPAD_DOWN:return 5;case KeyEvent.KEYCODE_DPAD_LEFT:return 6;case KeyEvent.KEYCODE_DPAD_RIGHT:return 7;case KeyEvent.KEYCODE_BUTTON_A:return 8;case KeyEvent.KEYCODE_BUTTON_B:return 0;case KeyEvent.KEYCODE_BUTTON_X:return 9;case KeyEvent.KEYCODE_BUTTON_Y:return 1;case KeyEvent.KEYCODE_BUTTON_L1:return 10;case KeyEvent.KEYCODE_BUTTON_R1:return 11;case KeyEvent.KEYCODE_BUTTON_START:return 3;case KeyEvent.KEYCODE_BUTTON_SELECT:return 2;default:return -1;}}
    @Override public boolean dispatchKeyEvent(KeyEvent e){int id=keyId(e.getKeyCode());if(id>=0){bit(keys,id,e.getAction()==KeyEvent.ACTION_DOWN);return true;}return super.dispatchKeyEvent(e);}
    @Override protected void onActivityResult(int request,int result,Intent data){super.onActivityResult(request,result,data);if(request==GOW_READ&&result==RESULT_OK&&data!=null&&data.getData()!=null){readGow(data.getData());return;}
        if(request==GOW_WRITE){if(result==RESULT_OK&&data!=null&&data.getData()!=null)writeGow(data.getData());else{gowExport=null;gowSource=null;gowBusy=false;gow.setEnabled(true);}return;}
        if(request==PICK&&result==RESULT_OK&&data!=null&&data.getData()!=null)start(data.getData(),false);}
    private void message(String s){runOnUiThread(()->{if(!isDestroyed()&&!isFinishing())status.setText(s);});}
    private void start(Uri uri,boolean diagnostic){if(worker!=null&&worker.isAlive())return;stop=false;saveRequested=false;touch.set(0);keys.set(0);choose.setEnabled(false);demo.setEnabled(false);
        worker=new Thread(()->runGame(uri,diagnostic),"emulation");worker.start();}
    private File importRom(Uri uri,MessageDigest digest)throws Exception{File dir=new File(getCacheDir(),isDoom()?"doom-content":"content");if(!dir.isDirectory()&&!dir.mkdirs())throw new IOException("Cache unavailable");File tmp=File.createTempFile("rom-",isDoom()?".wad":".gba",dir);
        try(InputStream in=getContentResolver().openInputStream(uri);OutputStream out=new FileOutputStream(tmp)){if(in==null)throw new IOException("File not readable");byte[] buf=new byte[65536];long count=0;int n;while((n=in.read(buf))!=-1){if(stop)throw new IOException("Import cancelled");count+=n;if(count>MAX_ROM)throw new IOException("ROM exceeds 64 MiB");digest.update(buf,0,n);out.write(buf,0,n);}if(count==0)throw new IOException("Empty ROM");if(isDoom())WadPreflight.inspect(tmp);return tmp;}catch(Exception e){tmp.delete();throw e;}}
    private String hex(byte[] a){StringBuilder b=new StringBuilder();for(byte x:a)b.append(String.format(java.util.Locale.ROOT,"%02x",x&255));return b.toString();}
    private void runGame(Uri uri,boolean diagnostic){File rom=null;File doomTempDir=null;AudioTrack audio=null;Bitmap bitmap=null;boolean opened=false;String result="Stopped";
        try{File lib=new File(getApplicationInfo().nativeLibraryDir,diagnostic?"libdiagnostic_core.so":isDoom()?"libprboom_libretro.so":"libmgba_libretro.so");if(!lib.isFile())throw new IOException("Core belum disertakan; lihat BUILD.md");MessageDigest hash=MessageDigest.getInstance("SHA-256");
            if(diagnostic){rom=File.createTempFile("test-",".demo",getCacheDir());try(FileOutputStream f=new FileOutputStream(rom)){f.write(1);}hash.update((byte)1);}else rom=importRom(uri,hash);
            String contentId=diagnostic?"diagnostic":hex(hash.digest());
            if(isDoom()){
                // Unique staging directory; fixed basename gives stable engine save slot.
                doomTempDir=java.nio.file.Files.createTempDirectory(rom.getParentFile().toPath(),"session-").toFile();
                File stable=new File(doomTempDir,"game.wad");
                if(!rom.renameTo(stable))throw new IOException("Cannot stage IWAD");
                rom=stable;
            }
            File saves=new File(getFilesDir(),(isDoom()?"doom-saves/":"saves/")+contentId);if(!saves.isDirectory()&&!saves.mkdirs())throw new IOException("Save directory unavailable");
            String err=isDoom()?NativeBridge.openDoom(lib.getPath(),rom.getPath(),saves.getPath(),doomMapped):NativeBridge.open(lib.getPath(),rom.getPath(),saves.getPath());if(err!=null)throw new IOException(err);opened=true;
            int rate=NativeBridge.rate();int min=AudioTrack.getMinBufferSize(rate,AudioFormat.CHANNEL_OUT_STEREO,AudioFormat.ENCODING_PCM_16BIT);
            if(min>0){audio=new AudioTrack.Builder().setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build()).setAudioFormat(new AudioFormat.Builder().setSampleRate(rate).setChannelMask(AudioFormat.CHANNEL_OUT_STEREO).setEncoding(AudioFormat.ENCODING_PCM_16BIT).build()).setBufferSizeInBytes(Math.max(min,rate/5)).setTransferMode(AudioTrack.MODE_STREAM).build();if(audio.getState()==AudioTrack.STATE_INITIALIZED)audio.play();else{audio.release();audio=null;}}
            long next=System.nanoTime(),lastSave=next;PlaybackClock clock=new PlaybackClock(NativeBridge.fps(),next);NativeBridge.telemetryReset();long previousPresent=0,lastReport=next;final int monitorFps=NativeBridge.fps()<45?30:60;short[] samples=new short[16384];Rect rect=new Rect();Paint paint=new Paint();paint.setFilterBitmap(false);boolean wasPaused=false;
            final AudioTrack sink=audio;
            final AudioPump.Sink audioWriter=(data,offset,count)->sink.write(data,offset,count,AudioTrack.WRITE_NON_BLOCKING);
            final java.util.function.BooleanSupplier audioCancelled=()->stop||paused;
            final java.util.function.LongSupplier audioClock=System::nanoTime;
            final Runnable audioWait=()->LockSupport.parkNanos(2_000_000L);
            message(diagnostic?"Tes kontrol asli ReGenesis (bukan NFS/God Hand)":isDoom()?"DOOM • save melalui menu game":"Core mGBA berjalan");
            while(!stop){if(paused){if(!wasPaused){NativeBridge.telemetryReset();previousPresent=0;if(!isDoom())NativeBridge.save();if(audio!=null){audio.pause();audio.flush();}wasPaused=true;}LockSupport.parkNanos(30000000);clock.reset(System.nanoTime());continue;}if(wasPaused){if(audio!=null)audio.play();clock.reset(System.nanoTime());wasPaused=false;}
                if(!NativeBridge.frame(touch.get()|keys.get()))throw new IOException("Frame failed");int w=NativeBridge.width(),h=NativeBridge.height();
                if(w>0&&h>0){if(bitmap==null||bitmap.getWidth()!=w||bitmap.getHeight()!=h){if(bitmap!=null)bitmap.recycle();bitmap=Bitmap.createBitmap(w,h,Bitmap.Config.ARGB_8888);}if(NativeBridge.videoBitmap(bitmap)){SurfaceHolder holder=screen.getHolder();if(holder.getSurface().isValid()){Canvas c=null;try{c=holder.lockCanvas();if(c!=null){c.drawColor(Color.BLACK);float scale=Math.min((float)c.getWidth()/w,(float)c.getHeight()/h);int dw=(int)(w*scale),dh=(int)(h*scale),left=(c.getWidth()-dw)/2,top=(c.getHeight()-dh)/2;rect.set(left,top,left+dw,top+dh);c.drawBitmap(bitmap,null,rect,paint);}}finally{if(c!=null){holder.unlockCanvasAndPost(c);long presented=System.nanoTime();if(previousPresent>0)NativeBridge.telemetryFrame((presented-previousPresent)/1000,monitorFps);previousPresent=presented;}else previousPresent=0;}}}}
                if(audio!=null){int n=NativeBridge.audio(samples);AudioPump.drain(samples,n,audioWriter,audioCancelled,audioClock,audioWait);}
                long now=System.nanoTime();if(now-lastReport>=10000000000L){
                    ActivityManager.MemoryInfo mi=new ActivityManager.MemoryInfo();((ActivityManager)getSystemService(ACTIVITY_SERVICE)).getMemoryInfo(mi);
                    int thermal=android.os.Build.VERSION.SDK_INT>=29?((PowerManager)getSystemService(POWER_SERVICE)).getCurrentThermalStatus():7;
                    int pss=(int)(android.os.Debug.getPss()/1024);
                    long[] m=NativeBridge.telemetryWindow((int)(mi.totalMem/1048576),(int)(mi.availMem/1048576),pss,thermal,monitorFps,mi.lowMemory);
                    if(m!=null)message((diagnostic?"Tes diagnostik":isDoom()?"DOOM":"GBA")+" • PSS "+pss+" MiB • p95 submit "+(m[2]/1000.0)+" ms • sample "+m[0]+" • "+new String[]{"Data kurang","Stabil/hold","Periksa beban","Uji kualitas lebih tinggi"}[(int)m[5]]+" • audio underruns "+(audio==null?"N/A":audio.getUnderrunCount())+" • pacing stalls "+clock.stalls());lastReport=now;
                }if(!isDoom()&&(saveRequested||now-lastSave>30000000000L)){if(!NativeBridge.save())message("Save failed");saveRequested=false;lastSave=now;}
                clock.next(System.nanoTime());long wait;while(!stop&&!paused&&(wait=clock.remaining(System.nanoTime()))>0)LockSupport.parkNanos(Math.min(wait,5_000_000L));
            }
        }catch(Exception|LinkageError e){result="Error: "+e.getMessage();}finally{if(opened){if(!isDoom()&&!NativeBridge.save())result+=" • Save failed";NativeBridge.close();}if(audio!=null){audio.release();}if(bitmap!=null)bitmap.recycle();if(rom!=null)rom.delete();if(doomTempDir!=null)doomTempDir.delete();final String finalResult=result;runOnUiThread(()->{if(!isDestroyed()&&!isFinishing()){status.setText(finalResult);choose.setEnabled(true);demo.setEnabled(true);if(finishAfterStop)finish();}});}}
    @Override protected void onPause(){paused=true;touch.set(0);keys.set(0);super.onPause();}
    @Override protected void onResume(){super.onResume();paused=false;}
    @Override protected void onDestroy(){stop=true;super.onDestroy();}
}
