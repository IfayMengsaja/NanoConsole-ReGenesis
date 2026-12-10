// SPDX-License-Identifier: GPL-2.0-or-later
package org.regenesis.nfs3probe;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.view.MotionEvent;
import android.view.View;
import java.util.Arrays;

/** Lightweight virtual pad overlay. Input state is forwarded to the Rust core. */
final class TouchControlsView extends View {
    interface Sink { void onTouchPad(boolean connected,int lx,int ly,int l2,int r2,int buttons); }
    private static final int NONE=0,STICK=1,GAS=2,BRAKE=3,CROSS=4,CIRCLE=5,SQUARE=6,TRIANGLE=7;
    private final Sink sink;private final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
    private final int[] ids=new int[10],zones=new int[10];
    private int lx,ly;private boolean visible=true;
    TouchControlsView(Context c,Sink sink){super(c);this.sink=sink;Arrays.fill(ids,-1);setClickable(true);setContentDescription("Virtual steering, accelerator, brake and game buttons");}
    private float unit(){return Math.min(getWidth(),getHeight());}
    private float sx(){return getWidth()*.17f;}private float sy(){return getHeight()*.77f;}
    private float sr(){return unit()*.135f;}
    private float bx(int zone){return getWidth()*(zone==GAS||zone==CROSS||zone==SQUARE?.77f:.93f);}
    private float by(int zone){return getHeight()*(zone==GAS||zone==BRAKE?.77f:zone==CROSS||zone==CIRCLE?.31f:.49f);}
    private float br(){return unit()*.065f;}
    private static float dist2(float x,float y,float cx,float cy){float dx=x-cx,dy=y-cy;return dx*dx+dy*dy;}
    private int zoneAt(float x,float y){
        if(dist2(x,y,sx(),sy())<=sr()*sr()*1.35f)return STICK;
        for(int z=GAS;z<=TRIANGLE;z++)if(dist2(x,y,bx(z),by(z))<=br()*br()*1.4f)return z;
        return NONE;
    }
    private int slotFor(int id){for(int i=0;i<ids.length;i++)if(ids[i]==id)return i;return -1;}
    private void assign(MotionEvent e,int index){
        int id=e.getPointerId(index),zone=zoneAt(e.getX(index),e.getY(index));
        if(zone==NONE||slotFor(id)>=0)return;
        for(int i=0;i<ids.length;i++)if(ids[i]<0){
            boolean occupied=false;for(int j=0;j<zones.length;j++)if(zones[j]==zone)occupied=true;
            if(occupied)return;ids[i]=id;zones[i]=zone;updateStick(e,index,zone);publish();invalidate();return;
        }
    }
    private void updateStick(MotionEvent e,int index,int zone){
        if(zone!=STICK)return;
        float radius=sr();lx=axis(e.getX(index),sx(),radius);ly=axis(e.getY(index),sy(),radius);
    }
    private static int axis(float v,float center,float radius){
        float n=Math.max(-1f,Math.min(1f,(v-center)/radius));
        if(Math.abs(n)<.08f)n=0;return Math.round(n*32767f);
    }
    private void release(int id){
        int i=slotFor(id);if(i<0)return;
        if(zones[i]==STICK){lx=0;ly=0;}ids[i]=-1;zones[i]=NONE;publish();invalidate();
    }
    private void publish(){
        int l2=0,r2=0,buttons=0,active=0;
        for(int z:zones){if(z==NONE)continue;active++;
            switch(z){case GAS:r2=255;buttons|=1<<7;break;case BRAKE:l2=255;buttons|=1<<6;break;
                case CROSS:buttons|=1;break;case CIRCLE:buttons|=1<<1;break;
                case SQUARE:buttons|=1<<2;break;case TRIANGLE:buttons|=1<<3;break;}
        }
        sink.onTouchPad(true,lx,ly,l2,r2,buttons);
    }
    void clear(){Arrays.fill(ids,-1);Arrays.fill(zones,NONE);lx=ly=0;publish();invalidate();}
    @Override protected void onDetachedFromWindow(){
        clear();sink.onTouchPad(false,0,0,0,0,0);super.onDetachedFromWindow();
    }
    @Override protected void onDraw(Canvas c){
        super.onDraw(c);if(!visible||getWidth()==0||getHeight()==0)return;
        paint.setStyle(Paint.Style.STROKE);paint.setStrokeWidth(3);paint.setColor(0x77ffffff);
        c.drawCircle(sx(),sy(),sr(),paint);c.drawCircle(sx()+lx/32767f*sr()*.55f,sy()+ly/32767f*sr()*.55f,sr()*.38f,paint);
        for(int z=GAS;z<=TRIANGLE;z++){
            c.drawCircle(bx(z),by(z),br(),paint);paint.setStyle(Paint.Style.FILL);paint.setTextAlign(Paint.Align.CENTER);
            paint.setTextSize(unit()*.045f);String label=z==GAS?"A":z==BRAKE?"B":z==CROSS?"X":z==CIRCLE?"O":z==SQUARE?"□":"△";
            c.drawText(label,bx(z),by(z)+paint.getTextSize()*.35f,paint);paint.setStyle(Paint.Style.STROKE);
        }
    }
    @Override public boolean onTouchEvent(MotionEvent e){
        int action=e.getActionMasked(),index=e.getActionIndex();
        if(action==MotionEvent.ACTION_DOWN||action==MotionEvent.ACTION_POINTER_DOWN)assign(e,index);
        else if(action==MotionEvent.ACTION_MOVE){
            for(int i=0;i<e.getPointerCount();i++){int s=slotFor(e.getPointerId(i));if(s>=0)updateStick(e,i,zones[s]);}
            publish();invalidate();
        }else if(action==MotionEvent.ACTION_UP||action==MotionEvent.ACTION_POINTER_UP)release(e.getPointerId(index));
        else if(action==MotionEvent.ACTION_CANCEL)clear();
        return true;
    }
}
