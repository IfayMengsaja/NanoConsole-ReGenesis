// SPDX-License-Identifier: GPL-2.0-or-later
package org.regenesis.nfs3probe;
import android.app.Activity;
import android.content.Context;
import android.hardware.input.InputManager;
import android.os.Handler;
import android.os.Looper;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;

final class AndroidInputBridge implements InputManager.InputDeviceListener {
    interface Sink {
        void onKey(int dik,boolean down);
        void onPad(int slot,Pad pad);
        void onClear();
    }
    static final class Pad {
        boolean connected,digitalL2,digitalR2;
        int lx,ly,rx,ry,l2,r2,analogL2,analogR2,buttons;
        void refreshTriggers(){
            l2=Math.max(analogL2,digitalL2?255:0);
            r2=Math.max(analogR2,digitalR2?255:0);
            if(l2>0)buttons|=1<<6;else buttons&=~(1<<6);
            if(r2>0)buttons|=1<<7;else buttons&=~(1<<7);
        }
        void clear(){connected=false;digitalL2=digitalR2=false;lx=ly=rx=ry=l2=r2=analogL2=analogR2=buttons=0;}
    }
    private final Activity activity;
    private final Sink sink;
    private final int[] deviceIds={-1,-1};
    private final Pad[] pads={new Pad(),new Pad()};
    private InputManager manager;
    private boolean registered;
    AndroidInputBridge(Activity activity,Sink sink){this.activity=activity;this.sink=sink;}
    private static boolean hasSource(int sources,int source){return (sources&source)==source;}
    private static boolean controller(InputDevice d){
        if(d==null)return false;int s=d.getSources();
        return hasSource(s,InputDevice.SOURCE_GAMEPAD)||hasSource(s,InputDevice.SOURCE_JOYSTICK)||hasSource(s,InputDevice.SOURCE_DPAD);
    }
    private int slotFor(int id,InputDevice d){
        if(id<0)return 0;
        for(int i=0;i<2;i++)if(deviceIds[i]==id)return i;
        if(!controller(d))return -1;
        for(int i=0;i<2;i++)if(deviceIds[i]<0){deviceIds[i]=id;pads[i].clear();pads[i].connected=true;publish(i);return i;}
        return -1;
    }
    private void publish(int slot){pads[slot].refreshTriggers();sink.onPad(slot,pads[slot]);}
    void onResume(){
        if(manager==null)manager=(InputManager)activity.getSystemService(Context.INPUT_SERVICE);
        if(manager!=null&&!registered){manager.registerInputDeviceListener(this,new Handler(Looper.getMainLooper()));registered=true;}
        if(manager!=null)for(int id:InputDevice.getDeviceIds()){InputDevice d=InputDevice.getDevice(id);if(controller(d))slotFor(id,d);}
    }
    void onPause(){
        if(manager!=null&&registered){manager.unregisterInputDeviceListener(this);registered=false;}
        for(int i=0;i<2;i++){deviceIds[i]=-1;pads[i].clear();}
        sink.onClear();
    }
    void close(){onPause();}
    private static int buttonForKey(int k){
        switch(k){
            case KeyEvent.KEYCODE_BUTTON_A:return 0;case KeyEvent.KEYCODE_BUTTON_B:return 1;
            case KeyEvent.KEYCODE_BUTTON_X:return 2;case KeyEvent.KEYCODE_BUTTON_Y:return 3;
            case KeyEvent.KEYCODE_BUTTON_L1:return 4;case KeyEvent.KEYCODE_BUTTON_R1:return 5;
            case KeyEvent.KEYCODE_BUTTON_L2:return 6;case KeyEvent.KEYCODE_BUTTON_R2:return 7;
            case KeyEvent.KEYCODE_BUTTON_SELECT:return 8;case KeyEvent.KEYCODE_BUTTON_START:return 9;
            case KeyEvent.KEYCODE_BUTTON_THUMBL:return 10;case KeyEvent.KEYCODE_BUTTON_THUMBR:return 11;
            case KeyEvent.KEYCODE_DPAD_UP:return 12;case KeyEvent.KEYCODE_DPAD_DOWN:return 13;
            case KeyEvent.KEYCODE_DPAD_LEFT:return 14;case KeyEvent.KEYCODE_DPAD_RIGHT:return 15;
            default:return -1;
        }
    }
    private static int dikForKey(int k){
        if(k>=KeyEvent.KEYCODE_A&&k<=KeyEvent.KEYCODE_Z){
            final int[] map={0x1e,0x30,0x2e,0x20,0x12,0x21,0x22,0x23,0x17,0x24,0x25,0x26,0x32,0x31,0x18,0x19,0x10,0x13,0x1f,0x14,0x16,0x2f,0x11,0x2d,0x15,0x2c};
            return map[k-KeyEvent.KEYCODE_A];
        }
        if(k>=KeyEvent.KEYCODE_1&&k<=KeyEvent.KEYCODE_9)return 0x02+k-KeyEvent.KEYCODE_1;
        if(k==KeyEvent.KEYCODE_0)return 0x0b;
        switch(k){
            case KeyEvent.KEYCODE_ESCAPE:case KeyEvent.KEYCODE_BACK:return 0x01;
            case KeyEvent.KEYCODE_MINUS:return 0x0c;
            case KeyEvent.KEYCODE_EQUALS:return 0x0d;case KeyEvent.KEYCODE_DEL:return 0x0e;
            case KeyEvent.KEYCODE_TAB:return 0x0f;case KeyEvent.KEYCODE_ENTER:return 0x1c;
            case KeyEvent.KEYCODE_CTRL_LEFT:return 0x1d;case KeyEvent.KEYCODE_A: return 0x1e;
            case KeyEvent.KEYCODE_SHIFT_LEFT:return 0x2a;case KeyEvent.KEYCODE_BACKSLASH:return 0x2b;
            case KeyEvent.KEYCODE_SHIFT_RIGHT:return 0x36;case KeyEvent.KEYCODE_ALT_LEFT:return 0x38;
            case KeyEvent.KEYCODE_SPACE:return 0x39;case KeyEvent.KEYCODE_CAPS_LOCK:return 0x3a;
            case KeyEvent.KEYCODE_F1:return 0x3b;case KeyEvent.KEYCODE_F2:return 0x3c;
            case KeyEvent.KEYCODE_F3:return 0x3d;case KeyEvent.KEYCODE_F4:return 0x3e;
            case KeyEvent.KEYCODE_F5:return 0x3f;case KeyEvent.KEYCODE_F6:return 0x40;
            case KeyEvent.KEYCODE_F7:return 0x41;case KeyEvent.KEYCODE_F8:return 0x42;
            case KeyEvent.KEYCODE_F9:return 0x43;case KeyEvent.KEYCODE_F10:return 0x44;
            case KeyEvent.KEYCODE_F11:return 0x57;case KeyEvent.KEYCODE_F12:return 0x58;
            case KeyEvent.KEYCODE_DPAD_UP:return 0xc8;case KeyEvent.KEYCODE_DPAD_DOWN:return 0xd0;
            case KeyEvent.KEYCODE_DPAD_LEFT:return 0xcb;case KeyEvent.KEYCODE_DPAD_RIGHT:return 0xcd;
            case KeyEvent.KEYCODE_HOME:return 0xc7;case KeyEvent.KEYCODE_MOVE_END:return 0xcf;
            case KeyEvent.KEYCODE_PAGE_UP:return 0xc9;case KeyEvent.KEYCODE_PAGE_DOWN:return 0xd1;
            default:return 0;
        }
    }
    private boolean padEvent(KeyEvent e){
        int s=e.getSource();
        return hasSource(s,InputDevice.SOURCE_GAMEPAD)||hasSource(s,InputDevice.SOURCE_DPAD);
    }
    boolean onKeyDown(KeyEvent e){
        InputDevice d=InputDevice.getDevice(e.getDeviceId());
        if(padEvent(e)){
            int slot=slotFor(e.getDeviceId(),d);int bit=buttonForKey(e.getKeyCode());
            if(slot>=0&&bit>=0){Pad p=pads[slot];p.connected=true;p.buttons|=1<<bit;
                if(bit==6)p.digitalL2=true;if(bit==7)p.digitalR2=true;publish(slot);return true;}
        }
        int dik=dikForKey(e.getKeyCode());if(dik!=0){sink.onKey(dik,true);return true;}return false;
    }
    boolean onKeyUp(KeyEvent e){
        InputDevice d=InputDevice.getDevice(e.getDeviceId());
        if(padEvent(e)){
            int slot=slotFor(e.getDeviceId(),d);int bit=buttonForKey(e.getKeyCode());
            if(slot>=0&&bit>=0){Pad p=pads[slot];p.buttons&=~(1<<bit);
                if(bit==6)p.digitalL2=false;if(bit==7)p.digitalR2=false;publish(slot);return true;}
        }
        int dik=dikForKey(e.getKeyCode());if(dik!=0){sink.onKey(dik,false);return true;}return false;
    }
    private static float stick(MotionEvent e,InputDevice d,int axis,int source){
        float v=e.getAxisValue(axis);InputDevice.MotionRange r=d.getMotionRange(axis,source);
        float flat=r==null?0.08f:r.getFlat();float a=Math.abs(v);
        if(a<=flat)return 0;return Math.copySign(Math.min(1f,(a-flat)/(1f-flat)),v);
    }
    private static float trigger(MotionEvent e,InputDevice d,int axis,int source){
        float v=e.getAxisValue(axis);InputDevice.MotionRange r=d.getMotionRange(axis,source);
        if(r!=null&&r.getMax()>r.getMin())v=(v-r.getMin())/(r.getMax()-r.getMin());
        else if(v<0)v=(v+1f)*0.5f;
        return Math.max(0f,Math.min(1f,v));
    }
    private static int s16(float v){return Math.max(-32768,Math.min(32767,Math.round(v*32767f)));}
    private static int trigger8(float v){return Math.max(0,Math.min(255,Math.round(v*255f)));}
    boolean onGenericMotionEvent(MotionEvent e){
        if(e.getAction()!=MotionEvent.ACTION_MOVE||!hasSource(e.getSource(),InputDevice.SOURCE_JOYSTICK))return false;
        InputDevice d=InputDevice.getDevice(e.getDeviceId());int slot=slotFor(e.getDeviceId(),d);
        if(slot<0||d==null)return false;
        Pad p=pads[slot];p.connected=true;
        p.lx=s16(stick(e,d,MotionEvent.AXIS_X,e.getSource()));
        p.ly=s16(stick(e,d,MotionEvent.AXIS_Y,e.getSource()));
        int rxAxis=d.getMotionRange(MotionEvent.AXIS_Z,e.getSource())!=null?MotionEvent.AXIS_Z:MotionEvent.AXIS_RX;
        int ryAxis=d.getMotionRange(MotionEvent.AXIS_RZ,e.getSource())!=null?MotionEvent.AXIS_RZ:MotionEvent.AXIS_RY;
        p.rx=s16(stick(e,d,rxAxis,e.getSource()));p.ry=s16(stick(e,d,ryAxis,e.getSource()));
        p.analogL2=trigger8(trigger(e,d,MotionEvent.AXIS_LTRIGGER,e.getSource()));
        p.analogR2=trigger8(trigger(e,d,MotionEvent.AXIS_RTRIGGER,e.getSource()));
        int hat=0;
        float hx=e.getAxisValue(MotionEvent.AXIS_HAT_X),hy=e.getAxisValue(MotionEvent.AXIS_HAT_Y);
        if(hy<-.5f)hat|=1<<12;if(hy>.5f)hat|=1<<13;if(hx<-.5f)hat|=1<<14;if(hx>.5f)hat|=1<<15;
        p.buttons=(p.buttons&~(0xf<<12))|hat;publish(slot);return true;
    }
    @Override public void onInputDeviceAdded(int id){
        InputDevice d=InputDevice.getDevice(id);
        if(controller(d))slotFor(id,d);
    }
    @Override public void onInputDeviceChanged(int id){
        InputDevice d=InputDevice.getDevice(id);if(controller(d))slotFor(id,d);
    }
    @Override public void onInputDeviceRemoved(int id){
        for(int i=0;i<2;i++)if(deviceIds[i]==id){deviceIds[i]=-1;pads[i].clear();publish(i);}
    }
}
