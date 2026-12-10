//! Bounded stereo PCM writes. C ABI is unchanged.
use std::ffi::{c_int,c_void};
type Sink=unsafe extern "C" fn(*mut c_void,*const i16,u32)->i32;
#[no_mangle]
pub unsafe extern "C" fn rg_pcm_write(sink:Option<Sink>,ctx:*mut c_void,pcm:*const i16,frames:u32,written:*mut u32)->c_int{
    let Some(out)=written.as_mut() else{return 0};
    *out=0;
    let Some(sink)=sink else{return 0};
    if (pcm.is_null()&&frames!=0)||frames>16384{return 0;}
    let mut idle=0;
    for _ in 0..64{
        if *out==frames{return 1;}
        let left=frames-*out;
        let n=sink(ctx,pcm.add(2*(*out as usize)),left);
        if n<0||n as u32>left{return 0;}
        if n==0{idle+=1;if idle>=3{return 0;}}else{idle=0;*out+=n as u32;}
    }
    (*out==frames) as c_int
}
#[cfg(test)]
mod tests{
    use super::*;
    unsafe extern "C" fn partial(_: *mut c_void,_:*const i16,n:u32)->i32{n.min(3) as i32}
    unsafe extern "C" fn idle(_: *mut c_void,_:*const i16,_:u32)->i32{0}
    #[test] fn bounded_write(){unsafe{
        let data=[0i16;16];let mut n=0;
        assert_eq!(rg_pcm_write(Some(partial),std::ptr::null_mut(),data.as_ptr(),8,&mut n),1);assert_eq!(n,8);
        assert_eq!(rg_pcm_write(Some(idle),std::ptr::null_mut(),data.as_ptr(),8,&mut n),0);assert_eq!(n,0);
    }}
}
