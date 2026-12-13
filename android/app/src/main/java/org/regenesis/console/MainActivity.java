// SPDX-License-Identifier: GPL-2.0-or-later
package org.regenesis.console;
import android.app.*;
import android.os.*;
import android.content.*;
import android.content.res.Configuration;
import android.graphics.*;
import android.media.*;
import android.net.Uri;
import android.util.TypedValue;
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
    private Thread worker; private TextView status; private SurfaceView screen; private View choose,demo;private Button gow;
    private static final int PICK=41, GOW_READ=42, GOW_WRITE=43, MAX_ROM=64*1024*1024;
    private int fg,bg;
    private byte[] gowExport;
    private Uri gowSource;
    private boolean gowBusy;
    private int gowPreset;
    // Motion tokens: Material 3 emphasized-decelerate for things entering, a fast "snap" ease for focus, accelerate for things leaving.
    private static final android.view.animation.PathInterpolator EMPH=new android.view.animation.PathInterpolator(.05f,.7f,.1f,1f),SNAP=new android.view.animation.PathInterpolator(.2f,0f,0f,1f),ACCEL=new android.view.animation.PathInterpolator(.3f,0f,.8f,.15f);
    private View[] tile=new View[0];
    private Stage stage;private TextView gameChip,bootTitle;private View boot;private TextView liveChip;private int gameTint;private android.animation.ObjectAnimator bootPulse;
    private String[][] cardsRef;private int focusIndex,lastW,lastH;private long actLockUntil;
    @Override public void onCreate(Bundle b){super.onCreate(b);
        th=UiTheme.load(this);bg=th.bg;fg=th.fg;lastW=getResources().getConfiguration().screenWidthDp;lastH=getResources().getConfiguration().screenHeightDp;
        final boolean tight=getResources().getConfiguration().screenHeightDp<400; // short window (small phone in landscape): drop the description line and shrink cards
        LinearLayout root=new LinearLayout(this);root.setOrientation(1);root.setPadding(dp(24),dp(tight?6:12),dp(24),dp(tight?6:12));ambient=new Ambient(this,th.bg,th.panel);
        launcher=new LinearLayout(this);launcher.setOrientation(1);root.addView(launcher,new LinearLayout.LayoutParams(-1,-1));
        // top bar: logo, name, memory chip, clock chip
        LinearLayout top=new LinearLayout(this);top.setGravity(Gravity.CENTER_VERTICAL);launcher.addView(top);
        int logoId=getResources().getIdentifier("ic_launcher_fg","drawable",getPackageName());
        if(logoId!=0){ImageView logo=new ImageView(this);logo.setImageResource(logoId);logo.setScaleX(1.6f);logo.setScaleY(1.6f);top.addView(logo,new LinearLayout.LayoutParams(dp(32),dp(32)));}
        TextView title=new TextView(this);title.setText(getResources().getConfiguration().screenWidthDp<400?"":isDoom()?"DOOM":"NanoConsole"); // narrow phone: the two chips need the room, the logo stays
        title.setTextColor(th.fg);title.setTextSize(17);title.setTypeface(display());title.setLetterSpacing(.06f);title.setSingleLine(true);title.setPadding(dp(12),0,0,0);top.addView(title,new LinearLayout.LayoutParams(0,-2,1));
        final TextView memChip=chip("Cache —");LinearLayout.LayoutParams chipLp=new LinearLayout.LayoutParams(-2,-2);chipLp.setMargins(0,0,dp(8),0);top.addView(memChip,chipLp);
        TextClock clock=new TextClock(this);clock.setFormat24Hour("HH:mm");clock.setFormat12Hour("h:mm a");clock.setTextColor(th.fg);clock.setTextSize(TypedValue.COMPLEX_UNIT_PX,cs(12));clock.setSingleLine(true);clock.setBackground(chipBg());clock.setPadding(dp(12),dp(4),dp(12),dp(4));top.addView(clock);
        // focused-game title and subtitle
        final TextView focusTitle=new TextView(this),focusSub=new TextView(this);
        focusTitle.setTextColor(th.fg);
        focusSub.setTextColor(th.muted());focusSub.setTextSize(13);focusSub.setSingleLine(true);focusSub.setEllipsize(android.text.TextUtils.TruncateAt.END);
        focusTitle.setTypeface(display());focusTitle.setLetterSpacing(.02f);focusTitle.setTextSize(24);focusTitle.setSingleLine(true);
        focusTag=new TextView(this);focusTag.setTextSize(TypedValue.COMPLEX_UNIT_PX,cs(11));focusTag.setSingleLine(true);focusTag.setEllipsize(android.text.TextUtils.TruncateAt.END);focusTag.setAllCaps(true);focusTag.setLetterSpacing(.14f);focusTag.setTextColor(th.accent);focusTag.setTypeface(display());focusTag.setBackground(th.glass(dp(10),1));focusTag.setPadding(dp(10),dp(3),dp(10),dp(3));
        LinearLayout titleRow=new LinearLayout(this);titleRow.setGravity(Gravity.CENTER_VERTICAL);titleRow.addView(focusTitle,new LinearLayout.LayoutParams(-2,-2));titleRow.addView(focusTag,margins(dp(12),0,0,0,0,-2,-2));
        launcher.addView(titleRow,margins(0,dp(6),0,0));launcher.addView(focusSub,margins(0,dp(2),0,dp(6)));if(tight)focusSub.setVisibility(View.GONE);
        final String[][] cards={
            {"DOOM","Built-in core","PrBoom core. Bring your own IWAD, or use Freedoom.","#7A2A1E","card_doom"},
            {"GBA","mGBA core","Import a Game Boy Advance ROM you own. Saves stay in private app storage.","#283784","card_handheld"},
            {"God of War","External port","Needs the upstream APK and your own copy of the game.","#A7714D","card_god_of_war"},
            {"NFS III","Probe only","Native probes for file access and packing. Not playable yet.","#801313","card_nfs_iii"},
            {"NFS Most Wanted","External port","Separate native port. Needs the upstream APK and your own game files.","#825E1E","card_nfs_most_wanted"},
            {"The Last of Us","External port","Separate app. Upstream reports tests on high-end phones only.","#B98A52","card_the_last_of_us"},
            {"Bloodborne","External port","Experimental separate app, Adreno only. Your own dump required.","#50646F","card_bloodborne"},
            {"Metal Gear Solid 2","External port","Separate app with your own OBB data. Large storage needed.","#1D4C58","card_mgs2"},
            {"Metal Gear Solid 3","Reference only","Upstream is a PS3 data tool, not an Android game.","#665C2E","card_mgs3"},
            {"God Hand","Reference only","PC project. Its README lists Android as planned.","#CB602B","card_god_hand"}};
        cardsRef=cards;
        final Runnable[] acts={this::launchDoom,()->choose.performClick(),this::showGow,this::showNfs3,this::showNfs,()->showMoreGames(3),()->showMoreGames(0),()->showMoreGames(4),()->showMoreGames(6),()->showMoreGames(7)};
        if(!isDoom()){
            if(th.layout==1){
                focusScale=1.03f;dimAlpha=th.light()?.92f:.8f;
                LinearLayout list=new LinearLayout(this);list.setOrientation(1);tile=new View[cards.length];
                for(int i=0;i<cards.length;i++){
                    final int k=i;LinearLayout row=new LinearLayout(this);row.setGravity(Gravity.CENTER_VERTICAL);row.setMinimumHeight(dp(56));row.setPadding(dp(8),dp(6),dp(12),dp(6));row.setBackground(th.glass(dp(16),1));row.setContentDescription(cards[i][0]+", "+cards[i][1]);
                    View thumb=new View(this);thumb.setBackground(cover(cards[i]));thumb.setClipToOutline(true);thumb.setOutlineProvider(new ViewOutlineProvider(){@Override public void getOutline(View v,Outline o){o.setRoundRect(0,0,v.getWidth(),v.getHeight(),dp(8));}});
                    row.addView(thumb,new LinearLayout.LayoutParams(dp(36),dp(45)));
                    LinearLayout col=new LinearLayout(this);col.setOrientation(1);col.setPadding(dp(12),0,0,0);
                    TextView n=new TextView(this);n.setText(cards[i][0]);n.setTextColor(th.fg);n.setTextSize(15);n.setTypeface(display());n.setSingleLine(true);
                    TextView t=new TextView(this);t.setText(cards[i][1]);t.setTextColor(th.muted());t.setTextSize(11);t.setSingleLine(true);
                    col.addView(n);col.addView(t);row.addView(col,new LinearLayout.LayoutParams(0,-2,1));
                    tile[i]=row;row.setOnClickListener(v->{if(focusIndex==k)activate(k,acts[k]);else focusCard(k,cards,focusTitle,focusSub,true);});
                    list.addView(row,margins(0,0,0,dp(8)));
                }
                ScrollView sv=new ScrollView(this);sv.setVerticalScrollBarEnabled(false);sv.setClipChildren(false);sv.setPadding(dp(4),dp(4),dp(4),dp(4));sv.setClipToPadding(false);sv.addView(list);launcher.addView(sv,new LinearLayout.LayoutParams(-1,0,1));
            }else{
                int cardH=Math.max(dp(tight?80:96),Math.min(dp(150),(int)((getResources().getDisplayMetrics().heightPixels-dp(tight?200:250))/1.25f))),cardW=cardH*4/5;
                LinearLayout strip=new LinearLayout(this);strip.setGravity(Gravity.CENTER_VERTICAL);strip.setClipChildren(false);
                tile=new View[cards.length];
                for(int i=0;i<cards.length;i++){
                    final int k=i;View c=new View(this);c.setContentDescription(cards[i][0]+", "+cards[i][1]);c.setBackground(cover(cards[i]));c.setClipToOutline(true);c.setOutlineProvider(new ViewOutlineProvider(){@Override public void getOutline(View v,Outline o){o.setRoundRect(0,0,v.getWidth(),v.getHeight(),dp(16));}});tile[i]=c;
                    c.setOnClickListener(v->{if(focusIndex==k)activate(k,acts[k]);else focusCard(k,cards,focusTitle,focusSub,true);});
                    strip.addView(c,margins(0,0,dp(16),0,0,cardW,cardH));
                }
                HorizontalScrollView hs=new HorizontalScrollView(this);hs.setHorizontalScrollBarEnabled(false);hs.setClipChildren(false);hs.setPadding(dp(14),dp(14),dp(14),dp(14));hs.setClipToPadding(false);hs.addView(strip);launcher.addView(hs);
            }
            focusCard(b==null?0:Math.max(0,Math.min(b.getInt("focus",0),cards.length-1)),cards,focusTitle,focusSub,false);
            for(int i=0;i<tile.length;i++){final int k=i;tile[i].setFocusable(true);tile[i].setOnFocusChangeListener((v,has)->{if(has&&focusIndex!=k)focusCard(k,cards,focusTitle,focusSub,true);});}
            gow=new Button(this); // keeps the GoW export busy-flag handling null-safe
        }else{focusTag.setVisibility(View.GONE);focusTitle.setText("DOOM");focusSub.setText("PrBoom core • original IWAD or Freedoom • save from the game menu");
            // hero: the cover with the focus ring, next to what the screen offers; the backdrop glows in the DOOM colour
            ambient.glow(0xFFC2452E,false);
            LinearLayout hero=new LinearLayout(this);hero.setGravity(Gravity.CENTER_VERTICAL);hero.setPadding(dp(14),dp(tight?2:8),0,dp(4));
            int cid=getResources().getIdentifier("card_doom","drawable",getPackageName());
            if(cid!=0){ImageView cv=new ImageView(this);cv.setImageResource(cid);cv.setScaleType(ImageView.ScaleType.CENTER_CROP);roundClip(cv,dp(16));cv.setForeground(th.focusRing(dp(16),dp(2)));hero.addView(cv,new LinearLayout.LayoutParams(dp(tight?64:132),dp(tight?80:165)));}
            LinearLayout facts=new LinearLayout(this);facts.setOrientation(1);facts.setPadding(dp(16),0,0,0);
            for(String f:new String[]{"Touch pad with analog stick","Freedoom or your own IWAD","Saves from the game menu"}){TextView c=chip(f);c.setTextColor(th.fg);facts.addView(c,margins(0,dp(3),0,dp(3),0,-2,-2));}
            hero.addView(facts);launcher.addView(hero);}
        // status line (messages from the session and ports)
        status=new TextView(this);status.setTextColor(th.muted());status.setTextSize(12);status.setMaxLines(2);status.setText("Offline • other ports run as separate apps");
        launcher.addView(status,margins(0,dp(4),0,dp(8)));
        // dock: pill with icon + label items
        LinearLayout dockRow=new LinearLayout(this);dockRow.setGravity(Gravity.CENTER_HORIZONTAL);launcher.addView(dockRow,margins(0,dp(4),0,0));
        LinearLayout dock=new LinearLayout(this);dock.setGravity(Gravity.CENTER_VERTICAL);dock.setPadding(dp(6),dp(6),dp(6),dp(6));
        dock.setBackground(th.glass(dp(26),1));dockRow.addView(dock);
        Runnable pick=()->{Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT);i.setType("*/*");i.addCategory(Intent.CATEGORY_OPENABLE);startActivityForResult(i,PICK);};
        if(!isDoom())dock.addView(dockItem("Play","ic_play_accent",true,()->activate(focusIndex,acts[focusIndex])));
        choose=dockItem(isDoom()?"Import IWAD":"Import","ic_import",isDoom(),pick);dock.addView(choose);
        demo=isDoom()?dockItem("Mode","ic_play",false,this::chooseDoomMode):dockItem("Test","ic_play",false,()->start(null,true));dock.addView(demo);
        if(!isDoom())dock.addView(dockItem("Ports","ic_ports",false,this::showMoreGames));
        if(!isDoom())dock.addView(dockItem("Appearance","ic_appearance",false,this::showAppearance));
        // game view: screen plus pad columns (side by side in landscape, below in portrait)
        screen=new SurfaceView(this);
        final boolean land=getResources().getConfiguration().orientation==Configuration.ORIENTATION_LANDSCAPE;
        game=new LinearLayout(this);game.setOrientation(land?0:1);game.setVisibility(View.GONE);root.addView(game,new LinearLayout.LayoutParams(-1,-1));
        // stage: the picture in a glass bezel with a halo in the game's colour; a boot overlay covers it until the first frame
        gameTint=isDoom()?0xC2452E:0x4A5FD4;stage=new Stage(this,gameTint);stage.addView(screen);boot=buildBoot();stage.addView(boot);
        LinearLayout strip=new LinearLayout(this);strip.setGravity(Gravity.CENTER_VERTICAL);
        gameChip=chip("");gameChip.setTextColor(th.fg);strip.addView(gameChip);strip.addView(new View(this),new LinearLayout.LayoutParams(0,1,1));
        liveChip=chip("Starting\u2026");strip.addView(liveChip);
        labelGame(false);
        LinearLayout mid=new LinearLayout(this);mid.setOrientation(1);mid.addView(strip,margins(0,dp(2),0,dp(6)));mid.addView(stage,new LinearLayout.LayoutParams(-1,0,1));
        if(!isDoom()){LinearLayout ss=new LinearLayout(this);ss.setGravity(Gravity.CENTER_HORIZONTAL);addControl(ss,"Select",2);addControl(ss,"Start",3);mid.addView(ss);}
        String[][] leftRows=isDoom()?new String[][]{{"Stop"},{"@gap"},{"@stick"},{"Back"}}:new String[][]{{"Stop","Save"},{"L"},{"@gap"},{"@dpad"}};
        String[][] rightRows=isDoom()?new String[][]{{"Menu","Map"},{"@gap"},{"@fire"},{"Prev","Next"}}:new String[][]{{"@top"},{"R"},{"@gap"},{"@ab"}};
        LinearLayout left=padColumn(leftRows,land),right=padColumn(rightRows,land);
        if(land){game.addView(left,new LinearLayout.LayoutParams(dp(132),-1));game.addView(mid,new LinearLayout.LayoutParams(0,-1,1));game.addView(right,new LinearLayout.LayoutParams(dp(132),-1));}
        else{game.addView(mid,new LinearLayout.LayoutParams(-1,0,1));LinearLayout bottom=new LinearLayout(this);bottom.addView(left,new LinearLayout.LayoutParams(0,-2,1));bottom.addView(right,new LinearLayout.LayoutParams(0,-2,1));game.addView(bottom);}
        root.setOnApplyWindowInsetsListener((v,insets)->{ v.setPadding(dp(24)+insets.getSystemWindowInsetLeft(),dp(12)+insets.getSystemWindowInsetTop(),dp(24)+insets.getSystemWindowInsetRight(),dp(12)+insets.getSystemWindowInsetBottom()); return insets; });
        FrameLayout frame=new FrameLayout(this);frame.addView(ambient,new FrameLayout.LayoutParams(-1,-1));frame.addView(root,new FrameLayout.LayoutParams(-1,-1));
        final View splash=b==null&&animationsOn()?buildSplash():null;if(splash!=null)frame.addView(splash,new FrameLayout.LayoutParams(-1,-1));
        setContentView(frame);root.requestApplyInsets();
        ActivityManager.MemoryInfo info=new ActivityManager.MemoryInfo();((ActivityManager)getSystemService(ACTIVITY_SERVICE)).getMemoryInfo(info);
        try{memChip.setText("Cache "+NativeBridge.cacheBudget(info.availMem/1048576,info.lowMemory)+" MiB");}catch(UnsatisfiedLinkError e){memChip.setText("Native runtime unavailable");choose.setEnabled(false);demo.setEnabled(false);}
        if(splash==null)playIntro(top,focusTitle,focusSub,dock);
        else{top.setAlpha(0);focusTitle.setAlpha(0);focusSub.setAlpha(0);dock.setAlpha(0);for(View t:tile)t.setAlpha(0);runSplash(splash,frame,()->playIntro(top,focusTitle,focusSub,dock));}
    }
    private boolean animationsOn(){return android.provider.Settings.Global.getFloat(getContentResolver(),android.provider.Settings.Global.ANIMATOR_DURATION_SCALE,1f)>0f;}
    private Typeface display(){if(displayFace==null){displayFace=Typeface.DEFAULT_BOLD;int id=getResources().getIdentifier("chakra_petch_semibold","font",getPackageName());if(id!=0)try{displayFace=getResources().getFont(id);}catch(android.content.res.Resources.NotFoundException e){}}return displayFace;}
    /** Short brand intro: mark and word-mark settle in, a thin line fills, then the screen dissolves into the launcher. */
    private View buildSplash(){
        FrameLayout f=new FrameLayout(this);f.setBackgroundColor(th.bg);f.setClickable(true);
        LinearLayout col=new LinearLayout(this);col.setOrientation(1);col.setGravity(Gravity.CENTER_HORIZONTAL);f.addView(col,new FrameLayout.LayoutParams(dp(260),-2,Gravity.CENTER)); // fixed width: wrap_content cut the word-mark to "Nano" on MEmu
        int logoId=getResources().getIdentifier("ic_launcher_fg","drawable",getPackageName());
        ImageView logo=new ImageView(this);if(logoId!=0)logo.setImageResource(logoId);logo.setTag("logo");col.addView(logo,new LinearLayout.LayoutParams(dp(96),dp(96)));
        TextView name=new TextView(this);name.setText("NanoConsole");name.setTextColor(th.fg);name.setTextSize(22);name.setTypeface(display());name.setLetterSpacing(.12f);name.setSingleLine(true);name.setGravity(Gravity.CENTER_HORIZONTAL);name.setTag("name");col.addView(name,margins(0,dp(4),0,0));
        TextView sub=new TextView(this);sub.setText("ReGenesis • offline");sub.setTextColor(th.muted());sub.setTextSize(11);sub.setLetterSpacing(.16f);sub.setAllCaps(true);sub.setSingleLine(true);sub.setGravity(Gravity.CENTER_HORIZONTAL);sub.setTag("sub");col.addView(sub,margins(0,dp(2),0,dp(20)));
        FrameLayout track=new FrameLayout(this);track.setBackground(th.glass(dp(2),1));View fill=new View(this);fill.setBackgroundColor(th.accent);fill.setPivotX(0);fill.setScaleX(0);fill.setTag("fill");track.addView(fill,new FrameLayout.LayoutParams(-1,-1));col.addView(track,new LinearLayout.LayoutParams(dp(120),dp(3)));
        return f;
    }
    private void runSplash(View splash,FrameLayout frame,Runnable done){
        View logo=splash.findViewWithTag("logo"),name=splash.findViewWithTag("name"),sub=splash.findViewWithTag("sub"),fill=splash.findViewWithTag("fill");
        logo.setAlpha(0);logo.setScaleX(.9f);logo.setScaleY(.9f);name.setAlpha(0);sub.setAlpha(0);
        logo.animate().alpha(1).scaleX(1f).scaleY(1f).setDuration(420).setInterpolator(EMPH).start();
        name.animate().alpha(1).setStartDelay(140).setDuration(380).setInterpolator(EMPH).start();sub.animate().alpha(1).setStartDelay(220).setDuration(380).setInterpolator(EMPH).start();
        fill.animate().scaleX(1f).setStartDelay(200).setDuration(800).setInterpolator(SNAP).start();
        splash.postDelayed(()->{splash.animate().alpha(0).setDuration(260).setInterpolator(ACCEL).withEndAction(()->{frame.removeView(splash);done.run();}).start();},1150);
    }
    /** On-screen analog stick. The core reads digital buttons, so the stick maps to the four direction bits (8-way) with a dead zone; pushing to the rim also holds Run (bit 1). */
    private static final class AnalogStick extends View{
        interface Out{void set(int mask);}
        private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);private final Path tri=new Path();private final int accent,ink;private final float d;private final Out out;
        private float kx,ky,cx,cy,travel,knobR;private int pointer=-1,lastMask;private Shader baseFill,knobFill;private android.animation.ValueAnimator back;
        AnalogStick(Context c,int accent,int ink,Out out){super(c);this.accent=accent;this.ink=ink&0xFFFFFF;this.out=out;d=c.getResources().getDisplayMetrics().density;setContentDescription("Move stick");}
        @Override protected void onSizeChanged(int w,int h,int ow,int oh){
            cx=w/2f;cy=h/2f;float r=Math.min(w,h)/2f-d;knobR=r*.38f;travel=r-knobR-d*3;
            baseFill=new RadialGradient(cx,cy,r,new int[]{0x10000000|ink,0x24000000|ink},null,Shader.TileMode.CLAMP);
            knobFill=new LinearGradient(0,-knobR,0,knobR,(accent&0xFFFFFF)|0xE6000000,((accent&0xFEFEFE)>>1)|0xE6000000,Shader.TileMode.CLAMP);
        }
        @Override protected void onDraw(Canvas c){
            float r=Math.min(getWidth(),getHeight())/2f-d;
            p.setStyle(Paint.Style.FILL);p.setShader(baseFill);c.drawCircle(cx,cy,r,p);p.setShader(null);
            p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(d);p.setColor(0x4A000000|ink);c.drawCircle(cx,cy,r,p);
            p.setColor(0x2A000000|ink);c.drawCircle(cx,cy,travel*.62f,p);
            p.setStyle(Paint.Style.FILL);p.setColor(0xB3000000|ink);float t=d*4;
            for(int i=0;i<4;i++){c.save();c.rotate(90f*i,cx,cy);tri.reset();tri.moveTo(cx,cy-r+d*7);tri.lineTo(cx-t,cy-r+d*7+t*1.4f);tri.lineTo(cx+t,cy-r+d*7+t*1.4f);tri.close();c.drawPath(tri,p);c.restore();}
            c.save();c.translate(cx+kx,cy+ky);
            p.setShader(knobFill);c.drawCircle(0,0,knobR,p);p.setShader(null);
            p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(d*1.5f);p.setColor(0x80FFFFFF);c.drawCircle(0,0,knobR,p);c.restore();
        }
        @Override public boolean onTouchEvent(MotionEvent e){
            switch(e.getActionMasked()){
                case MotionEvent.ACTION_DOWN:pointer=e.getPointerId(0);if(back!=null)back.cancel();move(e.getX(),e.getY());return true;
                case MotionEvent.ACTION_MOVE:{int i=e.findPointerIndex(pointer);if(i>=0)move(e.getX(i),e.getY(i));return true;}
                case MotionEvent.ACTION_UP:case MotionEvent.ACTION_CANCEL:release();return true;
            }
            return true;
        }
        private void move(float x,float y){
            float dx=x-cx,dy=y-cy,len=(float)Math.hypot(dx,dy);if(len>travel&&len>0){dx*=travel/len;dy*=travel/len;len=travel;}
            kx=dx;ky=dy;float nx=dx/travel,ny=dy/travel;int m=0;
            if(nx<-.35f)m|=1<<6;if(nx>.35f)m|=1<<7;if(ny<-.35f)m|=1<<4;if(ny>.35f)m|=1<<5;if(len>=travel*.92f)m|=1<<1;
            if(m!=lastMask){lastMask=m;out.set(m);}invalidate();
        }
        private void release(){
            pointer=-1;if(lastMask!=0){lastMask=0;out.set(0);}
            float sx=kx,sy=ky;back=android.animation.ValueAnimator.ofFloat(1f,0f);back.setDuration(140);back.addUpdateListener(v->{float f=(float)v.getAnimatedValue();kx=sx*f;ky=sy*f;invalidate();});back.start();
        }
        @Override protected void onDetachedFromWindow(){if(back!=null)back.cancel();super.onDetachedFromWindow();}
    }
    /** Soft backdrop: two colour orbs on the theme gradient. The upper orb takes the colour of the focused cover. */
    /** Rounds the corners of any view's drawing, including a SurfaceView on Android 7+; older versions simply stay square. */
    private static void roundClip(View v,final float radius){v.setOutlineProvider(new ViewOutlineProvider(){@Override public void getOutline(View x,Outline o){o.setRoundRect(0,0,x.getWidth(),x.getHeight(),radius);}});v.setClipToOutline(true);}
    /** Picture frame: keeps the game's aspect ratio, draws a soft halo in the game colour outside it and a one-piece glass rim over its edge. */
    private static final class Stage extends FrameLayout{
        private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);private final RectF r=new RectF();private final float d;private float ratio=1.5f;private int tint;private Shader rim;
        Stage(Context c,int tint){super(c);d=c.getResources().getDisplayMetrics().density;this.tint=tint&0xFFFFFF;setWillNotDraw(false);}
        void setRatio(float v){if(v>0&&Math.abs(v-ratio)>.001f){ratio=v;requestLayout();}}
        void setTint(int t){tint=t&0xFFFFFF;invalidate();}
        private int[] fit(int w,int h){int pad=Math.round(d*10),aw=Math.max(1,w-2*pad),ah=Math.max(1,h-2*pad),sw=aw,sh=Math.round(aw/ratio);if(sh>ah){sh=ah;sw=Math.round(ah*ratio);}return new int[]{sw,sh};}
        @Override protected void onMeasure(int ws,int hs){int w=MeasureSpec.getSize(ws),h=MeasureSpec.getSize(hs);setMeasuredDimension(w,h);int[] f=fit(w,h);int a=MeasureSpec.makeMeasureSpec(f[0],MeasureSpec.EXACTLY),b=MeasureSpec.makeMeasureSpec(f[1],MeasureSpec.EXACTLY);for(int i=0;i<getChildCount();i++)getChildAt(i).measure(a,b);}
        @Override protected void onLayout(boolean ch,int l,int t,int rr,int bb){int w=rr-l,h=bb-t;int[] f=fit(w,h);int x=(w-f[0])/2,y=(h-f[1])/2;r.set(x,y,x+f[0],y+f[1]);
            for(int i=0;i<getChildCount();i++){View c=getChildAt(i);c.layout(x,y,x+f[0],y+f[1]);roundClip(c,d*10);}
            rim=new LinearGradient(r.left,r.top,r.right,r.bottom,new int[]{0x99FFFFFF,0x1AFFFFFF,0x59FFFFFF},new float[]{0,.5f,1},Shader.TileMode.CLAMP);}
        @Override protected void onDraw(Canvas c){
            p.setShader(null);p.setStyle(Paint.Style.STROKE);float step=d*2;p.setStrokeWidth(step+1);
            for(int i=1;i<=18;i++){float f=1f-(i-1)/18f;p.setColor(((int)(0x48*f*f*f)<<24)|tint);float o=i*step-step/2;c.drawRoundRect(r.left-o,r.top-o,r.right+o,r.bottom+o,d*10+o,d*10+o,p);}
        }
        @Override protected void dispatchDraw(Canvas c){super.dispatchDraw(c);p.setShader(rim);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(d*1.5f);float h=d*.75f;c.drawRoundRect(r.left+h,r.top+h,r.right-h,r.bottom-h,d*10,d*10,p);p.setShader(null);}
    }
    /** Cross-shaped D-pad drawn as one glass shape; the arm under the thumb lights up in the accent colour. Slides between arms, diagonals allowed. */
    private static final class DPad extends View{
        interface Out{void set(int mask);}
        private final Paint fill=new Paint(Paint.ANTI_ALIAS_FLAG),rim=new Paint(Paint.ANTI_ALIAS_FLAG),hot=new Paint(Paint.ANTI_ALIAS_FLAG);private final Path cross=new Path();private final RectF[] arms={new RectF(),new RectF(),new RectF(),new RectF()};private final float d;private final Out out;private final int ink;private int mask=-1,pointer=-1;private float cx,cy,half;
        DPad(Context c,int accent,int ink,Out out){super(c);this.ink=ink&0xFFFFFF;d=c.getResources().getDisplayMetrics().density;this.out=out;setContentDescription("D-pad");
            CornerPathEffect e=new CornerPathEffect(d*6);fill.setPathEffect(e);rim.setPathEffect(e);rim.setStyle(Paint.Style.STROKE);rim.setStrokeWidth(d*1.5f);rim.setStrokeJoin(Paint.Join.ROUND);hot.setPathEffect(e);hot.setColor((accent&0xFFFFFF)|0x80000000);}
        @Override protected void onSizeChanged(int w,int h,int ow,int oh){float s=Math.min(w,h)-d*3,a=s/3f,x=(w-s)/2f,y=(h-s)/2f;cx=w/2f;cy=h/2f;half=s/2f;
            cross.reset();cross.moveTo(x+a,y);cross.lineTo(x+2*a,y);cross.lineTo(x+2*a,y+a);cross.lineTo(x+3*a,y+a);cross.lineTo(x+3*a,y+2*a);cross.lineTo(x+2*a,y+2*a);cross.lineTo(x+2*a,y+3*a);cross.lineTo(x+a,y+3*a);cross.lineTo(x+a,y+2*a);cross.lineTo(x,y+2*a);cross.lineTo(x,y+a);cross.lineTo(x+a,y+a);cross.close();
            arms[0].set(x+a,y,x+2*a,y+a);arms[1].set(x+a,y+2*a,x+2*a,y+3*a);arms[2].set(x,y+a,x+a,y+2*a);arms[3].set(x+2*a,y+a,x+3*a,y+2*a);
            fill.setShader(new LinearGradient(0,y,0,y+s,new int[]{0x38000000|ink,0x14000000|ink,0x0A000000|ink},new float[]{0,.5f,1},Shader.TileMode.CLAMP));
            rim.setShader(new LinearGradient(x,y,x+s,y+s,new int[]{0x99000000|ink,0x2A000000|ink,0x59000000|ink},new float[]{0,.5f,1},Shader.TileMode.CLAMP));}
        @Override protected void onDraw(Canvas c){c.drawPath(cross,fill);c.save();c.clipPath(cross);int m=Math.max(mask,0);if((m&(1<<4))!=0)c.drawRect(arms[0],hot);if((m&(1<<5))!=0)c.drawRect(arms[1],hot);if((m&(1<<6))!=0)c.drawRect(arms[2],hot);if((m&(1<<7))!=0)c.drawRect(arms[3],hot);c.restore();c.drawPath(cross,rim);}
        @Override public boolean onTouchEvent(MotionEvent e){
            switch(e.getActionMasked()){
                case MotionEvent.ACTION_DOWN:pointer=e.getPointerId(0);performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);set(e.getX(),e.getY());return true;
                case MotionEvent.ACTION_MOVE:{int i=e.findPointerIndex(pointer);if(i>=0)set(e.getX(i),e.getY(i));return true;}
                case MotionEvent.ACTION_UP:case MotionEvent.ACTION_CANCEL:pointer=-1;apply(0);return true;
            }
            return true;
        }
        private void set(float x,float y){float nx=(x-cx)/half,ny=(y-cy)/half;int m=0;if(nx<-.3f)m|=1<<6;else if(nx>.3f)m|=1<<7;if(ny<-.3f)m|=1<<4;else if(ny>.3f)m|=1<<5;apply(m);}
        private void apply(int m){if(m==mask)return;mask=m;out.set(m);invalidate();}
    }
    /** Cover, name and a small pulse shown over the stage until the first frame arrives. */
    private View buildBoot(){
        FrameLayout f=new FrameLayout(this);f.setBackgroundColor((th.bg&0xFFFFFF)|0xF2000000);
        LinearLayout col=new LinearLayout(this);col.setOrientation(1);col.setGravity(Gravity.CENTER_HORIZONTAL);
        int id=getResources().getIdentifier(isDoom()?"card_doom":"card_handheld","drawable",getPackageName());
        if(id!=0){ImageView iv=new ImageView(this);iv.setImageResource(id);iv.setScaleType(ImageView.ScaleType.CENTER_CROP);roundClip(iv,dp(12));col.addView(iv,new LinearLayout.LayoutParams(dp(64),dp(80)));}
        TextView t=bootTitle=new TextView(this);t.setTypeface(display());t.setTextColor(th.fg);t.setTextSize(18);t.setLetterSpacing(.06f);t.setPadding(0,dp(10),0,dp(8));col.addView(t);
        FrameLayout track=new FrameLayout(this);track.setBackground(th.glass(dp(2),1));track.setClipChildren(true);View pulse=new View(this);pulse.setBackgroundColor(th.accent);track.addView(pulse,new FrameLayout.LayoutParams(dp(40),-1));
        bootPulse=android.animation.ObjectAnimator.ofFloat(pulse,"translationX",0,dp(80));bootPulse.setDuration(700);bootPulse.setRepeatMode(android.animation.ValueAnimator.REVERSE);bootPulse.setRepeatCount(android.animation.ValueAnimator.INFINITE);
        col.addView(track,new LinearLayout.LayoutParams(dp(120),dp(3)));
        f.addView(col,new FrameLayout.LayoutParams(-2,-2,Gravity.CENTER));return f;
    }
    /** Names what is starting in the strip chip and the boot overlay: the real core, or the control test. */
    private void labelGame(boolean diagnostic){
        android.text.SpannableString nm=new android.text.SpannableString("\u25CF  "+(diagnostic?"Control test \u00B7 built-in":isDoom()?"DOOM \u00B7 PrBoom core":"GBA \u00B7 mGBA core"));nm.setSpan(new android.text.style.ForegroundColorSpan(th.accent),0,1,0);
        gameChip.setText(nm);if(bootTitle!=null)bootTitle.setText(diagnostic?"CONTROL TEST":isDoom()?"DOOM":"GBA");
    }
    private void showBoot(){liveChip.setText("Starting\u2026");stage.setTint(gameTint);if(ambient!=null)ambient.glow(0xFF000000|gameTint,true);boot.animate().cancel();boot.setAlpha(1f);boot.setVisibility(View.VISIBLE);if(animationsOn())bootPulse.start();}
    private void hideBoot(){if(bootPulse!=null)bootPulse.cancel();boot.animate().setStartDelay(0).alpha(0).setDuration(animationsOn()?320:0).withEndAction(()->boot.setVisibility(View.GONE)).start();}
    private static final class Ambient extends View{
        private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);private final int bg,panel;private int glow=0,from=0;private float t=1f;private android.animation.ValueAnimator anim;private Shader base;private static final android.animation.ArgbEvaluator EV=new android.animation.ArgbEvaluator();
        Ambient(Context c,int bg,int panel){super(c);this.bg=bg;this.panel=panel;}
        void glow(int color,boolean animate){from=blend(from,glow,t);if(anim!=null)anim.cancel();glow=color;if(!animate||getWidth()==0){from=glow;t=1f;invalidate();return;}t=0f;anim=android.animation.ValueAnimator.ofFloat(0f,1f);anim.setDuration(450);anim.addUpdateListener(v->{t=(float)v.getAnimatedValue();invalidate();});anim.start();}
        @Override protected void onDetachedFromWindow(){if(anim!=null)anim.cancel();super.onDetachedFromWindow();}
        @Override protected void onSizeChanged(int w,int h,int ow,int oh){base=new LinearGradient(0,0,w,h,bg,panel,Shader.TileMode.CLAMP);}
        private static int blend(int a,int b,float f){return (Integer)EV.evaluate(f,a,b);}
        @Override protected void onDraw(Canvas c){
            int w=getWidth(),h=getHeight();p.setShader(base);c.drawRect(0,0,w,h,p);
            int g=blend(from,glow,t)&0xFFFFFF;float r=Math.max(w,h)*.62f;
            p.setShader(new RadialGradient(w*.80f,h*.12f,r,0x59000000|g,g,Shader.TileMode.CLAMP));c.drawRect(0,0,w,h,p);
            p.setShader(new RadialGradient(w*.05f,h*1.0f,r*.7f,0x2E000000|g,g,Shader.TileMode.CLAMP));c.drawRect(0,0,w,h,p);p.setShader(null);
        }
    }
    /** Packages behind each launcher card (same order as the cards); an empty list means the card is not an external port. */
    private static final String[][] CARD_PKGS={{},{},{"com.luisxl.gowcollection"},{},{"com.nfsu1.androidevolved","com.nfsu2.androidevolved","com.nfsmw.androidevolved","com.nfscarbon.androidevolved"},{"com.armsx3","com.armsx3.play","com.daedalus.tlou.remastered"},{"com.ducvd89.bloodborne"},{"jp.konami.mgs2hd.shield"},{},{}};
    private String portBadge(int k){String[] p=k<CARD_PKGS.length?CARD_PKGS[k]:new String[0];if(p.length==0)return "";for(String s:p)if(getPackageManager().getLaunchIntentForPackage(s)!=null)return " \u00B7 installed";return " \u00B7 not installed";}
    private android.graphics.drawable.Drawable chipBg(){return th.glass(dp(16),1);}
    /** Text size in px for chrome (chips, tag, dock): follows the system font scale up to 1.3 so the dock and chips keep fitting; titles and body text scale fully. */
    private float cs(float sp){return sp*getResources().getDisplayMetrics().density*Math.min(getResources().getConfiguration().fontScale,1.3f);}
    private TextView chip(String t){TextView v=new TextView(this);v.setText(t);v.setTextSize(TypedValue.COMPLEX_UNIT_PX,cs(12));v.setSingleLine(true);v.setTextColor(th.accent);v.setBackground(chipBg());v.setPadding(dp(12),dp(4),dp(12),dp(4));return v;}
    /** Dock entry: icon + label, press-scale feedback. The primary entry uses the accent colour on a dark pill. */
    private TextView dockItem(String label,String iconName,boolean primary,Runnable action){
        TextView t=new TextView(this);boolean wide=getResources().getConfiguration().screenWidthDp>=520;boolean text=wide||primary;t.setText(text?label:"");t.setContentDescription(label);t.setTextSize(TypedValue.COMPLEX_UNIT_PX,cs(14));t.setSingleLine(true);t.setGravity(Gravity.CENTER);t.setMinHeight(dp(44));t.setMinWidth(dp(44));t.setPadding(dp(text?16:12),dp(8),dp(text?16:12),dp(8));
        t.setTextColor(primary?th.accent:th.fg);if(primary)t.setTypeface(Typeface.DEFAULT_BOLD);
        t.setBackground(primary?th.tintedSoft(th.accent,dp(22),1):null);
        int id=getResources().getIdentifier(iconName,"drawable",getPackageName());
        if(id!=0){android.graphics.drawable.Drawable d=getResources().getDrawable(id,getTheme()).mutate();d.setBounds(0,0,dp(20),dp(20));d.setTint(primary?th.accent:th.fg);t.setCompoundDrawables(d,null,null,null);t.setCompoundDrawablePadding(text?dp(8):0);}
        t.setOnTouchListener((v,e)->{int a=e.getActionMasked();if(a==MotionEvent.ACTION_DOWN)v.animate().scaleX(.94f).scaleY(.94f).setDuration(90).setInterpolator(SNAP).start();else if(a==MotionEvent.ACTION_UP||a==MotionEvent.ACTION_CANCEL)v.animate().scaleX(1f).scaleY(1f).setDuration(160).setInterpolator(SNAP).start();return false;});
        t.setOnClickListener(v->{if(v.isEnabled())action.run();});
        return t;
    }
    /** Moves focus: the chosen card grows and gets the ring, the rest dim; the title crossfades with a short upward slide. */
    private void focusCard(int k,String[][] cards,TextView title,TextView sub,boolean animate){
        focusIndex=k;focusTag.setText(cards[k][1]+portBadge(k));if(ambient!=null)ambient.glow(Color.parseColor(cards[k][3]),animate);
        for(int j=0;j<tile.length;j++){
            boolean on=j==k;tile[j].setForeground(on?th.focusRing(dp(10),dp(2)):null);
            float sc=on?focusScale:1f,al=on?1f:dimAlpha;
            if(animate)tile[j].animate().setStartDelay(0).scaleX(sc).scaleY(sc).alpha(al).setDuration(220).setInterpolator(SNAP).start();
            else{tile[j].setScaleX(sc);tile[j].setScaleY(sc);tile[j].setAlpha(al);}
        }
        if(!animate){title.setText(cards[k][0]);sub.setText(cards[k][2]);return;}
        title.animate().setStartDelay(0).alpha(0).setDuration(80).withEndAction(()->{title.setText(cards[k][0]);sub.setText(cards[k][2]);title.setTranslationY(dp(8));sub.setTranslationY(dp(8));
            title.animate().setStartDelay(0).alpha(1).translationY(0).setDuration(200).setInterpolator(EMPH).start();sub.animate().setStartDelay(0).alpha(1).translationY(0).setDuration(240).setInterpolator(EMPH).start();}).start();
        sub.animate().setStartDelay(0).alpha(0).setDuration(80).start();
    }
    /** Press pulse on the focused card, then run the action; screen changes use the crossfade in showGame. */
    private void activate(int k,Runnable action){
        long now=android.os.SystemClock.uptimeMillis();if(now<actLockUntil)return;actLockUntil=now+700; // a double tap must not start DOOM or a dialog twice
        if(tile.length==0){action.run();return;}
        View c=tile[k];
        c.animate().setStartDelay(0).scaleX(focusScale+.10f).scaleY(focusScale+.10f).setDuration(110).setInterpolator(SNAP).withEndAction(()->{c.animate().setStartDelay(0).scaleX(focusScale).scaleY(focusScale).setDuration(160).setInterpolator(SNAP).start();action.run();}).start();
    }
    /** Intro in the style of a console home screen: top bar fades in, cards fly in one by one, title and dock settle last. */
    private void playIntro(View top,View title,View sub,View dock){
        top.setAlpha(0);title.setAlpha(0);sub.setAlpha(0);dock.setAlpha(0);dock.setTranslationY(dp(16));
        top.animate().alpha(1).setDuration(300).setInterpolator(SNAP).start();
        title.animate().alpha(1).setStartDelay(120).setDuration(350).setInterpolator(EMPH).start();sub.animate().alpha(1).setStartDelay(160).setDuration(350).setInterpolator(EMPH).start();
        for(int i=0;i<tile.length;i++){View c=tile[i];float finalAlpha=i==focusIndex?1f:dimAlpha;c.setAlpha(0);c.setTranslationX(dp(56));
            c.animate().alpha(finalAlpha).translationX(0).setStartDelay(150+55L*i).setDuration(420).setInterpolator(EMPH).start();}
        dock.animate().alpha(1).translationY(0).setStartDelay(150+55L*tile.length).setDuration(380).setInterpolator(EMPH).start();
    }
    private float focusScale=1.14f,dimAlpha=.72f;private UiTheme th;private TextView focusTag;private Ambient ambient;private Typeface displayFace;
    private LinearLayout launcher,game;
    private int padId(String n){switch(n){case "←":return 6;case "↑":return 4;case "↓":return 5;case "→":return 7;case "B":case "Back":return 0;case "A":case "Use":return 8;case "L":return 10;case "R":return 11;case "Select":case "Map":return 2;case "Start":case "Menu":return 3;case "Fire":return 9;case "Run":return 1;case "Prev":return 12;case "Next":return 13;default:return -1;}}
    private LinearLayout padColumn(String[][] rows,boolean land){
        LinearLayout col=new LinearLayout(this);col.setOrientation(1);col.setMotionEventSplittingEnabled(true);
        for(String[] names:rows){
            if(names[0].equals("@gap")){if(land)col.addView(new View(this),new LinearLayout.LayoutParams(-1,0,1));continue;} // portrait columns wrap their height: a weighted gap would swallow the screen
            if(names[0].equals("@top")){col.addView(new View(this),new LinearLayout.LayoutParams(-1,dp(46)));continue;} // lines R up with L
            LinearLayout r=new LinearLayout(this);r.setMotionEventSplittingEnabled(true);r.setGravity(Gravity.CENTER_HORIZONTAL);
            for(String n:names){
                if(n.equals("@stick")){final int sm=(1<<1)|(1<<4)|(1<<5)|(1<<6)|(1<<7);r.addView(new AnalogStick(this,th.accent,th.light()?0x18202E:0xE8EEFF,m->touch.updateAndGet(x->(x&~sm)|m)),margins(dp(4),dp(10),dp(4),dp(4),0,dp(124),dp(124)));}
                else if(n.equals("@dpad")){final int dm=(1<<4)|(1<<5)|(1<<6)|(1<<7);r.addView(new DPad(this,th.accent,th.light()?0x18202E:0xFFFFFF,m->touch.updateAndGet(x->(x&~dm)|m)),margins(dp(4),dp(8),dp(4),dp(4),0,dp(124),dp(124)));}
                else if(n.equals("@fire")){FrameLayout f=new FrameLayout(this);f.setMotionEventSplittingEnabled(true);
                    f.addView(padRound("Run",1,0xFFC9D3DA,40,12),fl(40,2,0,Gravity.START|Gravity.BOTTOM,52));f.addView(padRound("Use",8,0xFF3AB86B,44,13),fl(44,0,0,Gravity.START|Gravity.BOTTOM,0));f.addView(padRound("Fire",9,0xFFE5503A,76,18),fl(76,0,0,Gravity.END|Gravity.BOTTOM,0));
                    r.addView(f,margins(dp(4),dp(4),dp(4),dp(4),0,dp(124),dp(152)));}
                else if(n.equals("@ab")){FrameLayout f=new FrameLayout(this);f.setMotionEventSplittingEnabled(true);
                    f.addView(padRound("B",0,0xFFE5503A,56,18),fl(56,0,0,Gravity.START|Gravity.BOTTOM,0));f.addView(padRound("A",8,0xFF3AB86B,64,18),fl(64,0,0,Gravity.END|Gravity.TOP,0));
                    r.addView(f,margins(dp(4),dp(4),dp(4),dp(4),0,dp(124),dp(120)));}
                else if(n.equals("Stop"))r.addView(cd(icon(button(names.length>1?"":"Stop",()->stop=true),"ic_stop"),"Stop"),margins(dp(4),dp(4),dp(4),dp(4),1));
                else if(n.equals("Save"))r.addView(cd(icon(button(names.length>1?"":"Save",()->saveRequested=true),"ic_save"),"Save"),margins(dp(4),dp(4),dp(4),dp(4),1));
                else addControl(r,n,padId(n));}
            col.addView(r);}
        return col;
    }
    /** Frame params for a circle of sizeDp pinned by gravity, lifted bottomDp from the bottom. */
    private FrameLayout.LayoutParams fl(int sizeDp,int l,int t,int gravity,int bottomDp){FrameLayout.LayoutParams p=new FrameLayout.LayoutParams(dp(sizeDp),dp(sizeDp),gravity);p.setMargins(dp(l),dp(t),0,dp(bottomDp));return p;}
    /** Wires a pad button: sets/clears its bit, shows the pressed state and gives a short haptic tick on touch-down. */
    private void bindPad(Button b,int id){b.setOnTouchListener((v,e)->{int a=e.getActionMasked();if(a==MotionEvent.ACTION_DOWN){v.setPressed(true);v.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);bit(touch,id,true);return true;}if(a==MotionEvent.ACTION_UP||a==MotionEvent.ACTION_CANCEL){v.setPressed(false);bit(touch,id,false);if(a==MotionEvent.ACTION_UP)v.performClick();return true;}return true;});}
    /** Round tinted-glass button (face buttons). */
    private Button padRound(String name,int id,int rgb,int sizeDp,int sp){Button b=new Button(this);b.setText(name);b.setAllCaps(false);b.setTextSize(sp);b.setTextColor(Color.WHITE);b.setTypeface(display());b.setPadding(0,0,0,0);b.setMinWidth(0);b.setMinimumWidth(0);b.setMinHeight(0);b.setMinimumHeight(0);b.setStateListAnimator(null);b.setBackground(th.tinted(rgb,-1,1));bindPad(b,id);return b;}
    private void showGame(boolean on){
        final View out=on?launcher:game,in=on?game:launcher;
        in.setAlpha(0);in.setScaleX(.97f);in.setScaleY(.97f);in.setVisibility(View.VISIBLE);
        out.animate().setStartDelay(0).alpha(0).setDuration(160).setInterpolator(ACCEL).withEndAction(()->{out.setVisibility(View.GONE);out.setAlpha(1);}).start();
        in.animate().alpha(1).scaleX(1f).scaleY(1f).setStartDelay(120).setDuration(300).setInterpolator(EMPH).start();
    }
    /** Puts a small drawable-nodpi icon (96 px source, drawn at 20 dp) left of the label; a missing icon is skipped. */
    private Button icon(Button b,String name){
        int id=getResources().getIdentifier(name,"drawable",getPackageName());
        if(id!=0){android.graphics.drawable.Drawable d=getResources().getDrawable(id,getTheme()).mutate();d.setBounds(0,0,dp(20),dp(20));d.setTint(th.fg);b.setCompoundDrawables(d,null,null,null);b.setCompoundDrawablePadding(dp(6));}
        return b;
    }
    /** Card art from res/drawable-nodpi (320x400, no rescale at decode); falls back to a drawn gradient if the file is missing. */
    private android.graphics.drawable.Drawable cover(String[] card){
        int id=getResources().getIdentifier(card[4],"drawable",getPackageName());
        if(id==0)return th.cover(Color.parseColor(card[3]),th.panel,false);
        return getResources().getDrawable(id,getTheme()).mutate();
    }
    private int dp(int v){return Math.round(v*getResources().getDisplayMetrics().density);}
    private LinearLayout.LayoutParams margins(int l,int t,int r,int b){return margins(l,t,r,b,0);}
    private LinearLayout.LayoutParams margins(int l,int t,int r,int b,float w){LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(w>0?0:-1,-2,w);p.setMargins(l,t,r,b);return p;}
    private LinearLayout.LayoutParams margins(int l,int t,int r,int b,float w,int width,int height){LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(width,height,w);p.setMargins(l,t,r,b);return p;}
    /** Dialog builder in the launcher's look: theme-matched panel, rounded, hairline edge, accent buttons. */
    private final class Dlg extends AlertDialog.Builder{
        Dlg(){super(MainActivity.this,th.light()?android.R.style.Theme_Material_Light_Dialog_Alert:android.R.style.Theme_Material_Dialog_Alert);}
        @Override public AlertDialog show(){
            AlertDialog d=create();
            android.graphics.drawable.GradientDrawable bg=new android.graphics.drawable.GradientDrawable();bg.setColor(th.panel);bg.setCornerRadius(dp(20));bg.setStroke(1,th.light()?0x2A000000:0x1FFFFFFF);
            d.getWindow().setBackgroundDrawable(bg);d.show();
            for(int w:new int[]{AlertDialog.BUTTON_POSITIVE,AlertDialog.BUTTON_NEGATIVE,AlertDialog.BUTTON_NEUTRAL}){Button b=d.getButton(w);if(b!=null)b.setTextColor(w==AlertDialog.BUTTON_POSITIVE?th.accent:th.muted());}
            return d;
        }
    }
    private void showAppearance(){
        final int[] sel={th.preset,th.layout};
        LinearLayout box=new LinearLayout(this);box.setOrientation(1);box.setPadding(24,12,24,0);
        android.content.Context dc=new android.view.ContextThemeWrapper(this,th.light()?android.R.style.Theme_Material_Light_Dialog_Alert:android.R.style.Theme_Material_Dialog_Alert); // popup follows the dialog theme
        Spinner colors=new Spinner(dc);colors.setAdapter(new ArrayAdapter<>(dc,android.R.layout.simple_spinner_dropdown_item,UiTheme.NAMES));colors.setSelection(sel[0]);
        Spinner layout=new Spinner(dc);layout.setAdapter(new ArrayAdapter<>(dc,android.R.layout.simple_spinner_dropdown_item,UiTheme.LAYOUTS));layout.setSelection(sel[1]);
        box.addView(colors);box.addView(layout);
        new Dlg().setTitle("Appearance • theme and layout").setView(box)
            .setNegativeButton("Cancel",null)
            .setPositiveButton("Apply",(d,w)->{if(worker!=null&&worker.isAlive()){status.setText("Stop the active session first.");return;}UiTheme.save(this,colors.getSelectedItemPosition(),layout.getSelectedItemPosition());recreate();}).show();
    }
    @Override protected void onSaveInstanceState(Bundle o){super.onSaveInstanceState(o);o.putInt("focus",focusIndex);}
    /** Sizes are computed once in onCreate, so a new window size rebuilds the screen. shortcut: skipped while a session runs (it would kill the game); the layout then catches up on the next rotation. */
    @Override public void onConfigurationChanged(android.content.res.Configuration c){
        super.onConfigurationChanged(c);
        if(c.screenWidthDp==lastW&&c.screenHeightDp==lastH)return;
        if(worker!=null&&worker.isAlive()||gowBusy)return;
        recreate();
    }
    private void launchDoom(){
        if(worker!=null&&worker.isAlive()||gowBusy){status.setText("Stop the active session first.");return;}
        File core=new File(getApplicationInfo().nativeLibraryDir,"libprboom_libretro.so");
        if(!core.isFile()){status.setText("The DOOM core is not included in this build.");return;}
        startActivity(new Intent(this,DoomActivity.class));
    }
    private void chooseDoomMode(){
        if(worker!=null&&worker.isAlive())return;
        new Dlg().setTitle("DOOM • asset profile")
            .setSingleChoiceItems(new String[]{"Baseline (default)","Memory-mapped (experimental)"},doomMapped?1:0,(d,w)->{doomMapped=w==1;status.setText(doomMapped?"Memory-mapped • experimental":"Baseline • default");d.dismiss();})
            .setNegativeButton("Cancel",null).show();
    }
    @Override public void onBackPressed(){
        if(isDoom()&&worker!=null&&worker.isAlive()){finishAfterStop=true;stop=true;status.setText("Closing DOOM session…");return;}
        if(worker!=null&&worker.isAlive()){stop=true;return;}
        super.onBackPressed();
    }
    // Package IDs confirmed in the upstream Android build files; no game binary is embedded.
    private void showNfs(){
        if(worker!=null&&worker.isAlive()){new Dlg().setMessage("Stop the active session first.").setPositiveButton("OK",null).show();return;}
        final String[] names={"Underground", "Underground 2", "Most Wanted (PC port, not Unlimited)", "Carbon (PC port)"};
        final String[] packages={"com.nfsu1.androidevolved","com.nfsu2.androidevolved","com.nfsmw.androidevolved","com.nfscarbon.androidevolved"};
        String[] entries=names.clone();
        for(int i=0;i<entries.length;i++) entries[i]+=(getPackageManager().getLaunchIntentForPackage(packages[i])!=null?" • detected":" • not detected");
        new Dlg().setTitle("Separate NFS ports (Android 10+)").setItems(entries,(d,w)->{
            Intent launch=getPackageManager().getLaunchIntentForPackage(packages[w]);
            if(launch==null){new Dlg().setMessage("Port not installed or cannot be opened. See docs/EXTERNAL_PORTS.md. You need the upstream APK and your own original game files.").setPositiveButton("OK",null).show();return;}
            try{startActivity(launch);}catch(ActivityNotFoundException|SecurityException e){status.setText("Cannot open port: "+e.getMessage());}
        }).setNegativeButton("Cancel",null).show();
    }
    private Intent externalLaunch(String pkg){
        if(pkg.isEmpty())return null;
        Intent result=getPackageManager().getLaunchIntentForPackage(pkg);
        if(result==null&&pkg.equals("com.armsx3"))result=getPackageManager().getLaunchIntentForPackage("com.armsx3.play");
        return result;
    }
    private void showMoreGames(){showMoreGames(-1);}
    private void showNfs3(){new Dlg().setTitle("NFS III • probes only").setMessage("ReGenesis ships native file-access and packing probes for NFS III. The game itself is not playable here yet. See docs/NFS3.md if present.").setPositiveButton("OK",null).show();}
    private void showMoreGames(int pick){
        if(worker!=null&&worker.isAlive()){
            new Dlg().setMessage("Stop the active session first.")
                .setPositiveButton("OK",null).show();
            return;
        }
        // Each entry is an independently installed Android port or emulator.
        // ReGenesis never bundles their code, APKs, game executables, BIOS or assets.
        final String[][] games={
            {"Bloodborne • Android (experimental, Adreno)", "com.ducvd89.bloodborne",
                "https://github.com/ducvd89/Bloodborne-Android",
                "Native ARM64 AOT + Vulkan Android port. Use your own PS4 1.09 dump. Only Adreno is supported for gameplay; Mali is not. On a 4 GB phone, prepare the code on a PC, not on the phone. Start at 360p/30 FPS with frame generation off; an experimental profile, not a compatibility guarantee."},
            {"DOOM / Doom II / Final Doom • CookieDoom", "com.cookie.doom",
                "https://github.com/CanavarIT/CookieDoom",
                "Android port of Chocolate Doom. Supports your own WADs or Freedoom. ReGenesis does not ship commercial WADs."},
            {"The Last of Us (2013) • PS3 / ARMSX3 (primary)", "com.armsx3",
                "https://github.com/ARMSX2/ARMSX3/releases",
                "Separate ARM64 PS3 emulator. Original PS3 release, not Remastered. Use official firmware and your own copy of the game. Release 1.8.1 has an Android 11+ variant, but 4 GB RAM and GPU compatibility are unproven. Do not force frame generation."},
            {"The Last of Us Remastered • Daedalus Android (alternative)", "com.daedalus.tlou.remastered",
                "https://github.com/erickmendes22/tlou-remastered-android/releases",
                "ARM64/FEX/Vulkan Android port. Needs Android 11+, a Vulkan device and a supported PS4 dump. Public testing focuses on high-end Snapdragon; 4 GB RAM performance is not guaranteed."},
            {"Metal Gear Solid 2 HD • Android ARM64", "jp.konami.mgs2hd.shield",
                "https://github.com/luisxl15/METAL-GEAR-SOLID-2-Sons-of-Liberty-for-Android/releases",
                "Static recompilation from ARM32 to ARM64. Needs base.apk and OBB from your own NVIDIA SHIELD copy. The README asks for about 12 GB of free space; still beta."},
            {"Metal Gear Solid 1 • PS1 / DuckStation", "com.github.stenzek.duckstation",
                "https://play.google.com/store/apps/details?id=com.github.stenzek.duckstation",
                "MGS1 runs through a separate PlayStation 1 emulator. Add your own disc image and your own PS1 BIOS dump in DuckStation."},
            {"Metal Gear Solid 3 HD Undub • PS3 tool only", "",
                "https://github.com/kingjinxy/Metal-Gear-Solid-3-HD-Undub-PS3",
                "This repository is a Python tool that builds an undub from US/Japan PS3 data. It is not an APK or Android port and cannot be launched from ReGenesis yet."},
            {"God Hand • PC project, Android planned", "",
                "https://github.com/God-Hand-Rearmed/God-Hand-Rearmed",
                "Static recompilation of the PS2 game for PC. Its README lists Android under Coming Soon, so there is nothing to install on a phone yet."}
        };
        String[] labels=new String[games.length];
        for(int i=0;i<games.length;i++){
            Intent launch=externalLaunch(games[i][1]);
            labels[i]=games[i][0]+(launch!=null?" • installed":(games[i][1].isEmpty()?" • reference only":" • not installed"));
        }
        android.content.DialogInterface.OnClickListener open=(dialog,index)->{
                String[] game=games[index];
                Intent launch=externalLaunch(game[1]);
                if(launch!=null){
                    try{startActivity(launch);}
                    catch(ActivityNotFoundException|SecurityException e){
                        status.setText("Cannot open port: "+e.getMessage());
                    }
                    return;
                }
                new Dlg().setTitle(game[0])
                    .setMessage(game[3]+"\n\nOfficial source: "+game[2])
                    .setNegativeButton("Close",null)
                    .setPositiveButton("Open source page",(d,w)->{
                        try{startActivity(new Intent(Intent.ACTION_VIEW,Uri.parse(game[2])));}
                        catch(ActivityNotFoundException|SecurityException e){
                            status.setText("Cannot open source page: "+e.getMessage());
                        }
                    }).show();
            };
        if(pick>=0&&pick<games.length)open.onClick(null,pick);
        else new Dlg().setTitle("More games • separate apps").setItems(labels,open).setNegativeButton("Close",null).show();
    }
    private void showGow(){
        if(gowBusy)return;
        if(worker!=null&&worker.isAlive()){new Dlg().setMessage("Stop the active session first.").setPositiveButton("OK",null).show();return;}
        new Dlg().setTitle("God of War Collection • external port")
            .setMessage("Requires the upstream APK to be installed and your own copy of the game. For a 4 GB phone: Resolution 1x, FPS 30, VSync On, HD Textures Off. Combat, audio, QTEs and saves are not changed. ReGenesis cannot configure another app's renderer or guarantee FPS.")
            .setNegativeButton("Cancel",null).setNeutralButton("Export preset",(d,w)->pickGowOptions()).setPositiveButton("Open port",(d,w)->{
                Intent launch=getPackageManager().getLaunchIntentForPackage("com.luisxl.gowcollection");
                if(launch==null){new Dlg().setMessage("The God of War port is not installed or cannot be opened. See docs/GOD_OF_WAR.md in the ReGenesis source.").setPositiveButton("OK",null).show();return;}
                try{startActivity(launch);}catch(ActivityNotFoundException|SecurityException e){new Dlg().setMessage("Cannot open port: "+e.getMessage()).setPositiveButton("OK",null).show();}
            }).show();
    }
    private void pickGowOptions(){
        new Dlg().setTitle("God of War preset (manual test)")
            .setItems(new String[]{"1x • 30 FPS • original textures (start here)","2x • 30 FPS • original textures (try once stable)"},(d,w)->{
                gowPreset=w;
                Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT);i.setType("*/*");i.addCategory(Intent.CATEGORY_OPENABLE);startActivityForResult(i,GOW_READ);
            }).setNegativeButton("Cancel",null).show();
    }
    private void readGow(Uri src){
        gowBusy=true;gow.setEnabled(false);gowSource=src;final int preset=gowPreset;
        new Thread(()->{
            byte[] result=null;String error=null;
            try(InputStream in=getContentResolver().openInputStream(src);ByteArrayOutputStream out=new ByteArrayOutputStream()){
                if(in==null)throw new IOException("File cannot be read");byte[] block=new byte[4096];int n;
                while((n=in.read(block))!=-1){if(out.size()+n>1024*1024)throw new IOException("Config exceeds 1 MiB");out.write(block,0,n);}
                result=NativeBridge.gowProfile(out.toByteArray(),preset);if(result==null)throw new IOException("Invalid config");
            }catch(Exception|LinkageError e){error=e.getMessage();}
            final byte[] bytes=result;final String problem=error;
            runOnUiThread(()->{
                if(isDestroyed()||isFinishing())return;
                if(bytes==null){gowBusy=false;gow.setEnabled(true);gowSource=null;status.setText("Failed to build preset: "+problem);return;}
                gowExport=bytes;Intent i=new Intent(Intent.ACTION_CREATE_DOCUMENT);i.addCategory(Intent.CATEGORY_OPENABLE);i.setType("application/octet-stream");i.putExtra(Intent.EXTRA_TITLE,preset==0?"vitart_options-low.ini":"vitart_options-balanced.ini");
                try{startActivityForResult(i,GOW_WRITE);}catch(ActivityNotFoundException e){gowExport=null;gowSource=null;gowBusy=false;gow.setEnabled(true);status.setText("File picker unavailable");}
            });
        },"gow-profile-read").start();
    }
    private void writeGow(Uri dest){
        final byte[] bytes=gowExport;gowExport=null;
        if(bytes==null||dest.equals(gowSource)){gowBusy=false;gow.setEnabled(true);gowSource=null;status.setText("Export cancelled: choose a new destination file");return;}
        gowSource=null;
        new Thread(()->{
            String result="Preset exported. Apply it manually after backing up the original config.";
            try(OutputStream out=getContentResolver().openOutputStream(dest,"wt")){if(out==null)throw new IOException("Destination file unavailable");out.write(bytes);}
            catch(Exception e){result="Export failed: "+e.getMessage();}
            final String msg=result;runOnUiThread(()->{if(!isDestroyed()&&!isFinishing()){gowBusy=false;gow.setEnabled(true);status.setText(msg);}});
        },"gow-profile-write").start();
    }
    private Button cd(Button b,String d){b.setContentDescription(d);return b;}
    private Button button(String s,Runnable r){Button b=new Button(this);b.setText(s);b.setAllCaps(false);b.setTextSize(13);b.setTextColor(th.fg);b.setMinHeight(dp(38));b.setMinimumHeight(dp(38));b.setStateListAnimator(null);b.setBackground(th.glass(dp(19),1));b.setOnClickListener(v->r.run());return b;}
    private void bit(AtomicInteger mask,int id,boolean down){int b=1<<id;mask.updateAndGet(x->down?x|b:x&~b);}
    /** Pill-shaped glass pad button (Menu, Map, L, R, Select ...). */
    private void addControl(LinearLayout row,String name,int id){Button b=new Button(this);b.setText(name);b.setAllCaps(false);b.setTextSize(12);b.setTextColor(th.fg);b.setPadding(0,0,0,0);b.setMinWidth(0);b.setMinimumWidth(0);b.setMinHeight(0);b.setMinimumHeight(0);b.setStateListAnimator(null);
        boolean shoulder=name.equals("L")||name.equals("R");b.setBackground(th.glass(shoulder?dp(10):dp(19),1));bindPad(b,id);
        LinearLayout.LayoutParams lp=name.equals("Select")||name.equals("Start")?new LinearLayout.LayoutParams(dp(96),dp(34)):new LinearLayout.LayoutParams(0,dp(shoulder?32:38),1);lp.setMargins(dp(4),dp(4),dp(4),dp(4));row.addView(b,lp);}
    private int keyId(int k){switch(k){case KeyEvent.KEYCODE_DPAD_UP:return 4;case KeyEvent.KEYCODE_DPAD_DOWN:return 5;case KeyEvent.KEYCODE_DPAD_LEFT:return 6;case KeyEvent.KEYCODE_DPAD_RIGHT:return 7;case KeyEvent.KEYCODE_BUTTON_A:return 8;case KeyEvent.KEYCODE_BUTTON_B:return 0;case KeyEvent.KEYCODE_BUTTON_X:return 9;case KeyEvent.KEYCODE_BUTTON_Y:return 1;case KeyEvent.KEYCODE_BUTTON_L1:return 10;case KeyEvent.KEYCODE_BUTTON_R1:return 11;case KeyEvent.KEYCODE_BUTTON_START:return 3;case KeyEvent.KEYCODE_BUTTON_SELECT:return 2;default:return -1;}}
    @Override public boolean dispatchKeyEvent(KeyEvent e){int id=keyId(e.getKeyCode());if(id>=0&&worker!=null&&worker.isAlive()){bit(keys,id,e.getAction()==KeyEvent.ACTION_DOWN);return true;}return super.dispatchKeyEvent(e);}
    @Override protected void onActivityResult(int request,int result,Intent data){super.onActivityResult(request,result,data);if(request==GOW_READ&&result==RESULT_OK&&data!=null&&data.getData()!=null){readGow(data.getData());return;}
        if(request==GOW_WRITE){if(result==RESULT_OK&&data!=null&&data.getData()!=null)writeGow(data.getData());else{gowExport=null;gowSource=null;gowBusy=false;gow.setEnabled(true);}return;}
        if(request==PICK&&result==RESULT_OK&&data!=null&&data.getData()!=null)start(data.getData(),false);}
    private void message(String s){runOnUiThread(()->{if(!isDestroyed()&&!isFinishing())status.setText(s);});}
    private void start(Uri uri,boolean diagnostic){if(worker!=null&&worker.isAlive())return;labelGame(diagnostic);showBoot();showGame(true);stop=false;saveRequested=false;touch.set(0);keys.set(0);choose.setEnabled(false);demo.setEnabled(false);
        worker=new Thread(()->runGame(uri,diagnostic),"emulation");worker.start();}
    private File importRom(Uri uri,MessageDigest digest)throws Exception{File dir=new File(getCacheDir(),isDoom()?"doom-content":"content");if(!dir.isDirectory()&&!dir.mkdirs())throw new IOException("Cache unavailable");File tmp=File.createTempFile("rom-",isDoom()?".wad":".gba",dir);
        try(InputStream in=getContentResolver().openInputStream(uri);OutputStream out=new FileOutputStream(tmp)){if(in==null)throw new IOException("File not readable");byte[] buf=new byte[65536];long count=0;int n;while((n=in.read(buf))!=-1){if(stop)throw new IOException("Import cancelled");count+=n;if(count>MAX_ROM)throw new IOException("ROM exceeds 64 MiB");digest.update(buf,0,n);out.write(buf,0,n);}if(count==0)throw new IOException("Empty ROM");if(isDoom())WadPreflight.inspect(tmp);return tmp;}catch(Exception e){tmp.delete();throw e;}}
    private String hex(byte[] a){StringBuilder b=new StringBuilder();for(byte x:a)b.append(String.format(java.util.Locale.ROOT,"%02x",x&255));return b.toString();}
    private void runGame(Uri uri,boolean diagnostic){File rom=null;File doomTempDir=null;AudioTrack audio=null;Bitmap bitmap=null;boolean opened=false;String result="Stopped";
        try{File lib=new File(getApplicationInfo().nativeLibraryDir,diagnostic?"libdiagnostic_core.so":isDoom()?"libprboom_libretro.so":"libmgba_libretro.so");if(!lib.isFile())throw new IOException("Core not included; see BUILD.md");MessageDigest hash=MessageDigest.getInstance("SHA-256");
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
            long next=System.nanoTime(),lastSave=next;PlaybackClock clock=new PlaybackClock(NativeBridge.fps(),next);NativeBridge.telemetryReset();long previousPresent=0,lastReport=next;final int monitorFps=NativeBridge.fps()<45?30:60;short[] samples=new short[16384];Rect rect=new Rect();Paint paint=new Paint();paint.setFilterBitmap(false);boolean wasPaused=false,shown=false;int audioResets=0;
            final AudioTrack sink=audio;
            final AudioPump.Sink audioWriter=(data,offset,count)->sink.write(data,offset,count,AudioTrack.WRITE_NON_BLOCKING);
            final java.util.function.BooleanSupplier audioCancelled=()->stop||paused;
            final java.util.function.LongSupplier audioClock=System::nanoTime;
            final Runnable audioWait=()->LockSupport.parkNanos(2_000_000L);
            message(diagnostic?"ReGenesis control test (not NFS/God Hand)":isDoom()?"DOOM • save from the game menu":"mGBA core running");
            while(!stop){if(paused){if(!wasPaused){NativeBridge.telemetryReset();previousPresent=0;if(!isDoom())NativeBridge.save();if(audio!=null){audio.pause();audio.flush();}wasPaused=true;}LockSupport.parkNanos(30000000);clock.reset(System.nanoTime());continue;}if(wasPaused){if(audio!=null)audio.play();clock.reset(System.nanoTime());wasPaused=false;}
                if(!NativeBridge.frame(touch.get()|keys.get()))throw new IOException("Frame failed");int w=NativeBridge.width(),h=NativeBridge.height();
                if(w>0&&h>0){if(bitmap==null||bitmap.getWidth()!=w||bitmap.getHeight()!=h){if(bitmap!=null)bitmap.recycle();bitmap=Bitmap.createBitmap(w,h,Bitmap.Config.ARGB_8888);final float ar=(float)w/h;runOnUiThread(()->stage.setRatio(ar));}if(NativeBridge.videoBitmap(bitmap)){SurfaceHolder holder=screen.getHolder();if(holder.getSurface().isValid()){Canvas c=null;try{c=holder.lockCanvas();if(c!=null){c.drawColor(Color.BLACK);float scale=Math.min((float)c.getWidth()/w,(float)c.getHeight()/h);int dw=(int)(w*scale),dh=(int)(h*scale),left=(c.getWidth()-dw)/2,top=(c.getHeight()-dh)/2;rect.set(left,top,left+dw,top+dh);c.drawBitmap(bitmap,null,rect,paint);if(!shown){shown=true;runOnUiThread(this::hideBoot);}}}finally{if(c!=null){holder.unlockCanvasAndPost(c);long presented=System.nanoTime();if(previousPresent>0)NativeBridge.telemetryFrame((presented-previousPresent)/1000,monitorFps);previousPresent=presented;}else previousPresent=0;}}}}
                if(audio!=null){int n=NativeBridge.audio(samples);try{AudioPump.drain(samples,n,audioWriter,audioCancelled,audioClock,audioWait);}catch(IOException e){if(!AudioPump.STALL.equals(e.getMessage()))throw e;audio.pause();audio.flush();audio.play();audioResets++;}} // a stalled sink costs a short silence, not the session
                long now=System.nanoTime();if(now-lastReport>=10000000000L){
                    ActivityManager.MemoryInfo mi=new ActivityManager.MemoryInfo();((ActivityManager)getSystemService(ACTIVITY_SERVICE)).getMemoryInfo(mi);
                    int thermal=android.os.Build.VERSION.SDK_INT>=29?((PowerManager)getSystemService(POWER_SERVICE)).getCurrentThermalStatus():7;
                    int pss=(int)(android.os.Debug.getPss()/1024);{final int pn=pss;runOnUiThread(()->liveChip.setText("PSS "+pn+" MiB"));}
                    long[] m=NativeBridge.telemetryWindow((int)(mi.totalMem/1048576),(int)(mi.availMem/1048576),pss,thermal,monitorFps,mi.lowMemory);
                    if(m!=null)message((diagnostic?"Diagnostic test":isDoom()?"DOOM":"GBA")+" • PSS "+pss+" MiB • p95 submit "+(m[2]/1000.0)+" ms • sample "+m[0]+" • "+new String[]{"Not enough data","Stable/hold","Check load","Try higher quality"}[(int)m[5]]+" • audio underruns "+(audio==null?"N/A":audio.getUnderrunCount())+" • audio resets "+audioResets+" • pacing stalls "+clock.stalls());lastReport=now;
                }if(!isDoom()&&(saveRequested||now-lastSave>30000000000L)){if(!NativeBridge.save())message("Save failed");saveRequested=false;lastSave=now;}
                clock.next(System.nanoTime());long wait;while(!stop&&!paused&&(wait=clock.remaining(System.nanoTime()))>0)LockSupport.parkNanos(Math.min(wait,5_000_000L));
            }
        }catch(Exception|LinkageError e){result="Error: "+e.getMessage();}finally{if(opened){if(!isDoom()&&!NativeBridge.save())result+=" • Save failed";NativeBridge.close();}if(audio!=null){audio.release();}if(bitmap!=null)bitmap.recycle();if(rom!=null)rom.delete();if(doomTempDir!=null)doomTempDir.delete();final String finalResult=result;runOnUiThread(()->{if(!isDestroyed()&&!isFinishing()){status.setText(finalResult);showGame(false);choose.setEnabled(true);demo.setEnabled(true);if(finishAfterStop)finish();}});}}
    @Override protected void onPause(){paused=true;touch.set(0);keys.set(0);super.onPause();}
    @Override protected void onResume(){super.onResume();paused=false;if(cardsRef!=null&&focusTag!=null)focusTag.setText(cardsRef[focusIndex][1]+portBadge(focusIndex));} // a port installed or removed meanwhile
    @Override protected void onDestroy(){stop=true;super.onDestroy();}
}
