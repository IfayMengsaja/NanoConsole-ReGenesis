//! Fixed-capacity Android input state. No heap allocation on poll or event paths.
use std::{ptr, sync::{Mutex,OnceLock}};
const PAD_COUNT:u32=16;
const BUTTON_MASK:u32=(1<<PAD_COUNT)-1;
const QUEUE_CAP:usize=256;
#[repr(C)]
#[derive(Clone,Copy,Debug,PartialEq,Eq)]
pub struct RgInputPad {
    pub connected:i32,
    pub lx:i16,pub ly:i16,pub rx:i16,pub ry:i16,
    pub l2:u8,pub r2:u8,
    pub buttons:u32,
}
impl Default for RgInputPad {
    fn default()->Self{Self{connected:0,lx:0,ly:0,rx:0,ry:0,l2:0,r2:0,buttons:0}}
}
#[derive(Clone,Copy,Default)]
struct KeyEvent{dik:u8,down:u8}
struct KeyQueue{items:[KeyEvent;QUEUE_CAP],head:usize,len:usize}
impl Default for KeyQueue{
    fn default()->Self{Self{items:[KeyEvent::default();QUEUE_CAP],head:0,len:0}}
}
impl KeyQueue{
    fn push(&mut self,dik:u8,down:bool){
        if self.len==QUEUE_CAP{return;}
        let at=(self.head+self.len)&(QUEUE_CAP-1);
        self.items[at]=KeyEvent{dik,down:down as u8};self.len+=1;
    }
    fn pop(&mut self)->Option<KeyEvent>{
        if self.len==0{return None;}
        let e=self.items[self.head];self.head=(self.head+1)&(QUEUE_CAP-1);self.len-=1;Some(e)
    }
}
struct InputState{
    keys:[u8;256],events:KeyQueue,messages:KeyQueue,
    physical:[RgInputPad;2],touch:[RgInputPad;2],split:bool,
}
impl Default for InputState{
    fn default()->Self{Self{keys:[0;256],events:KeyQueue::default(),messages:KeyQueue::default(),
        physical:[RgInputPad::default();2],touch:[RgInputPad::default();2],split:false}}
}
impl InputState{
    fn set_key(&mut self,dik:u8,down:bool){
        if dik==0||self.keys[dik as usize]==down as u8{return;}
        self.keys[dik as usize]=down as u8;self.events.push(dik,down);self.messages.push(dik,down);
    }
    fn set_pad(dst:&mut RgInputPad,connected:bool,lx:i32,ly:i32,rx:i32,ry:i32,l2:i32,r2:i32,buttons:u32){
        *dst=if connected{RgInputPad{connected:1,lx:lx.clamp(-32768,32767) as i16,
            ly:ly.clamp(-32768,32767) as i16,rx:rx.clamp(-32768,32767) as i16,
            ry:ry.clamp(-32768,32767) as i16,l2:l2.clamp(0,255) as u8,
            r2:r2.clamp(0,255) as u8,buttons:buttons&BUTTON_MASK}}else{RgInputPad::default()};
    }
    fn merged(&self,slot:usize)->RgInputPad{
        let p=self.physical[slot];let t=self.touch[slot];
        let pick=|a:i16,b:i16|if b!=0{b}else{a};
        RgInputPad{connected:((p.connected!=0||t.connected!=0) as i32),
            lx:pick(p.lx,t.lx),ly:pick(p.ly,t.ly),rx:pick(p.rx,t.rx),ry:pick(p.ry,t.ry),
            l2:p.l2.max(t.l2),r2:p.r2.max(t.r2),buttons:p.buttons|t.buttons}
    }
    // Upstream input.h semantics: when split-screen is inactive, both pads can
    // drive player one. Once player two's DirectInput device is acquired, pad two
    // is routed exclusively to player two.
    fn primary(&self)->RgInputPad{
        let first=self.merged(0);
        if self.split { first } else { Self::combine(first,self.merged(1)) }
    }
    fn second(&self)->RgInputPad{
        if self.split { self.merged(1) } else { RgInputPad::default() }
    }
    fn combine(a:RgInputPad,b:RgInputPad)->RgInputPad{
        if a.connected==0{return b;}
        if b.connected==0{return a;}
        let pick=|x:i16,y:i16|if x!=0{x}else{y};
        RgInputPad{connected:1,lx:pick(a.lx,b.lx),ly:pick(a.ly,b.ly),
            rx:pick(a.rx,b.rx),ry:pick(a.ry,b.ry),l2:a.l2.max(b.l2),
            r2:a.r2.max(b.r2),buttons:a.buttons|b.buttons}
    }
    fn clear(&mut self){
        for k in 1..256{if self.keys[k]!=0{self.set_key(k as u8,false);}}
        self.physical=[RgInputPad::default();2];self.touch=[RgInputPad::default();2];self.split=false;
    }
}
static INPUT:OnceLock<Mutex<InputState>>=OnceLock::new();
fn with_input<R>(f:impl FnOnce(&mut InputState)->R)->R{
    let lock=INPUT.get_or_init(||Mutex::new(InputState::default()));
    let mut state=lock.lock().unwrap_or_else(|e|e.into_inner());f(&mut state)
}
#[no_mangle]
pub extern "C" fn rg_input_set_key(dik:u32,down:i32)->i32{
    if dik==0||dik>255{return 0;}with_input(|s|s.set_key(dik as u8,down!=0));1
}
#[no_mangle]
pub extern "C" fn rg_input_set_pad(slot:u32,connected:i32,lx:i32,ly:i32,rx:i32,ry:i32,l2:i32,r2:i32,buttons:u32)->i32{
    if slot>1{return 0;}with_input(|s|InputState::set_pad(&mut s.physical[slot as usize],connected!=0,lx,ly,rx,ry,l2,r2,buttons));1
}
#[no_mangle]
pub extern "C" fn rg_input_set_touch_pad(slot:u32,connected:i32,lx:i32,ly:i32,rx:i32,ry:i32,l2:i32,r2:i32,buttons:u32)->i32{
    if slot>1{return 0;}with_input(|s|InputState::set_pad(&mut s.touch[slot as usize],connected!=0,lx,ly,rx,ry,l2,r2,buttons));1
}
#[no_mangle]
pub unsafe extern "C" fn rg_input_poll(keys:*mut u8,pad:*mut RgInputPad)->i32{
    if keys.is_null()||pad.is_null(){return 0;}
    with_input(|s|{ptr::copy_nonoverlapping(s.keys.as_ptr(),keys,256);pad.write(s.primary());});1
}
#[no_mangle]
pub unsafe extern "C" fn rg_input_poll_pad2(pad:*mut RgInputPad)->i32{
    if pad.is_null(){return 0;}with_input(|s|pad.write(s.second()));1
}
unsafe fn pop_event(messages:bool,dik:*mut u8,down:*mut i32)->i32{
    if dik.is_null()||down.is_null(){return 0;}
    with_input(|s|{
        let event=if messages{s.messages.pop()}else{s.events.pop()};
        match event{Some(e)=>{dik.write(e.dik);down.write(e.down as i32);1},None=>0}
    })
}
#[no_mangle]
pub unsafe extern "C" fn rg_input_key_event(dik:*mut u8,down:*mut i32)->i32{pop_event(false,dik,down)}
#[no_mangle]
pub unsafe extern "C" fn rg_input_key_msg(dik:*mut u8,down:*mut i32)->i32{pop_event(true,dik,down)}
#[no_mangle]
pub extern "C" fn rg_input_pads()->i32{2}
#[no_mangle]
pub extern "C" fn rg_input_split(on:i32){with_input(|s|s.split=on!=0);}
#[no_mangle]
pub extern "C" fn rg_input_is_split()->i32{with_input(|s|s.split as i32)}
#[no_mangle]
pub extern "C" fn rg_input_clear(){with_input(InputState::clear);}
#[cfg(test)]
mod tests{
    use super::*;
    #[test]fn key_state_and_two_independent_queues(){
        let mut s=InputState::default();s.set_key(0x1e,true);s.set_key(0x1e,true);
        assert_eq!(s.keys[0x1e],1);assert_eq!(s.events.len,1);assert_eq!(s.messages.len,1);
        let a=s.events.pop().unwrap();let b=s.messages.pop().unwrap();
        assert_eq!((a.dik,a.down),(0x1e,1));assert_eq!((b.dik,b.down),(0x1e,1));
        s.set_key(0x1e,false);assert_eq!(s.keys[0x1e],0);
    }
    #[test]fn physical_and_touch_pads_merge_without_losing_players(){
        let mut s=InputState::default();
        InputState::set_pad(&mut s.physical[0],true,12000,0,0,0,40,0,1);
        InputState::set_pad(&mut s.touch[0],true,0,22000,0,0,0,255,2);
        InputState::set_pad(&mut s.physical[1],true,-1000,0,0,0,0,0,4);
        let p=s.merged(0);assert_eq!((p.lx,p.ly,p.l2,p.r2,p.buttons),(12000,22000,40,255,3));
        assert_eq!(s.merged(1).lx,-1000);assert_eq!(s.merged(1).buttons,4);
    }
    #[test]fn input_values_are_clamped_and_disconnect_releases(){
        let mut s=InputState::default();
        InputState::set_pad(&mut s.physical[0],true,99999,-99999,0,0,999,-1,u32::MAX);
        let p=s.merged(0);assert_eq!((p.lx,p.ly,p.l2,p.r2,p.buttons),(32767,-32768,255,0,BUTTON_MASK));
        InputState::set_pad(&mut s.physical[0],false,0,0,0,0,0,0,0);
        assert_eq!(s.merged(0),RgInputPad::default());
    }
    #[test]fn focus_clear_sends_key_up_and_resets_controllers(){
        let mut s=InputState::default();s.set_key(0x39,true);
        InputState::set_pad(&mut s.physical[0],true,100,200,0,0,0,0,1);s.split=true;
        s.clear();assert_eq!(s.keys[0x39],0);
        assert_eq!(s.events.pop().unwrap().down,1); // queued key-down predates focus loss
        assert_eq!(s.events.pop().unwrap().down,0); // focus loss emits the matching key-up
        assert_eq!(s.messages.pop().unwrap().down,1);
        assert_eq!(s.messages.pop().unwrap().down,0);
        assert_eq!(s.merged(0),RgInputPad::default());assert!(!s.split);
    }
    #[test]fn bounded_key_queue_drops_overflow_but_state_stays_current(){
        let mut s=InputState::default();
        for i in 0..128u8{s.set_key(i+1,true);s.set_key(i+1,false);}
        assert_eq!(s.events.len,QUEUE_CAP);
        s.set_key(1,true);assert_eq!(s.keys[1],1);assert_eq!(s.events.len,QUEUE_CAP);
    }
    #[test]fn player_count_and_split_state(){
        let mut s=InputState::default();assert_eq!(rg_input_pads(),2);
        s.split=true;assert!(s.split);s.split=false;assert!(!s.split);
    }
    #[test]fn both_pads_drive_player_one_until_split_screen_is_acquired(){
        let mut s=InputState::default();
        InputState::set_pad(&mut s.physical[0],true,1200,0,0,0,0,0,1);
        InputState::set_pad(&mut s.physical[1],true,2400,0,0,0,0,0,2);
        let together=s.primary();
        assert_eq!(together.connected,1);assert_eq!(together.lx,1200);assert_eq!(together.buttons,3);
        assert_eq!(s.second(),RgInputPad::default());
        s.split=true;
        let p1=s.primary();let p2=s.second();
        assert_eq!((p1.lx,p1.buttons),(1200,1));
        assert_eq!((p2.lx,p2.buttons),(2400,2));
    }
    #[test]fn second_pad_can_drive_player_one_if_it_is_the_only_connected_pad(){
        let mut s=InputState::default();
        InputState::set_pad(&mut s.physical[1],true,-5000,0,0,0,0,0,8);
        let p=s.primary();assert_eq!(p.connected,1);assert_eq!(p.lx,-5000);assert_eq!(p.buttons,8);
    }
}
