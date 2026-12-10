//! Native render worker, preserving the existing C ABI.
use std::{alloc::{alloc, dealloc, Layout}, collections::VecDeque, ffi::{c_int,c_uint,c_void},
    ptr::{self,NonNull}, sync::{Arc,Condvar,Mutex}, thread::{self,JoinHandle}};

#[repr(C)]
#[derive(Clone,Copy)]
pub struct RgQueueOps {
    init: Option<unsafe extern "C" fn(*mut c_void)->c_int>,
    execute: Option<unsafe extern "C" fn(*mut c_void,c_uint,*const c_void,usize)->c_int>,
    cleanup: Option<unsafe extern "C" fn(*mut c_void)>,
}
struct Payload { ptr: NonNull<u8>, layout: Layout }
// Unique owned allocation; no access by the submitter after copying.
unsafe impl Send for Payload {}
impl Payload {
    unsafe fn copy(src:*const c_void, bytes:usize)->Option<Self>{
        // C descriptors can contain pointers and padding. Preserve raw bytes and alignment.
        let layout=Layout::from_size_align(bytes,16).ok()?;
        let ptr=NonNull::new(alloc(layout))?;
        ptr::copy_nonoverlapping(src.cast::<u8>(),ptr.as_ptr(),bytes);
        Some(Self{ptr,layout})
    }
}
impl Drop for Payload { fn drop(&mut self){unsafe{dealloc(self.ptr.as_ptr(),self.layout)}} }
struct Entry { op:c_uint, data:Payload, ticket:u64 }
#[derive(Default)]
struct State {
    entries:VecDeque<Entry>, used:usize, peak:usize, issued:u64, completed:u64,
    ready:bool, stopping:bool, failed:bool, done:bool,
}
struct Shared { state:Mutex<State>, cv:Condvar, budget:usize }
pub struct RgQueue { shared:Arc<Shared>, thread:Option<JoinHandle<()>> }
#[derive(Clone,Copy)]
struct Context(*mut c_void);
// The C ABI requires this context to outlive close and be exclusively used by worker callbacks.
unsafe impl Send for Context {}
impl Context {
    unsafe fn init(self,ops:RgQueueOps)->bool{(ops.init.unwrap())(self.0)!=0}
    unsafe fn execute(self,ops:RgQueueOps,e:&Entry)->bool{
        (ops.execute.unwrap())(self.0,e.op,e.data.ptr.as_ptr().cast(),e.data.layout.size())!=0
    }
    unsafe fn cleanup(self,ops:RgQueueOps){(ops.cleanup.unwrap())(self.0)}
}
fn run(s:Arc<Shared>,ops:RgQueueOps,ctx:Context){
    let ok=unsafe{ctx.init(ops)};
    let mut st=s.state.lock().unwrap();
    st.ready=true;
    if !ok {st.failed=true;st.stopping=true;}
    s.cv.notify_all();
    while !st.failed {
        while st.entries.is_empty()&&!st.stopping {st=s.cv.wait(st).unwrap();}
        let Some(e)=st.entries.pop_front() else {break};
        s.cv.notify_all();drop(st);
        let ok=unsafe{ctx.execute(ops,&e)};
        let size=e.data.layout.size();let ticket=e.ticket;drop(e);
        st=s.state.lock().unwrap();
        st.used-=size;
        if ok {st.completed=ticket;} else {
            st.failed=true;st.stopping=true;st.entries.clear();st.used=0;
        }
        s.cv.notify_all();
    }
    drop(st);unsafe{ctx.cleanup(ops)};
    let mut st=s.state.lock().unwrap();st.done=true;s.cv.notify_all();
}
#[no_mangle]
pub unsafe extern "C" fn rg_queue_open(budget:usize,ops:RgQueueOps,ctx:*mut c_void)->*mut RgQueue{
    if budget==0||ops.init.is_none()||ops.execute.is_none()||ops.cleanup.is_none(){return ptr::null_mut();}
    let mut state=State::default();
    if state.entries.try_reserve_exact(64).is_err(){return ptr::null_mut();}
    let shared=Arc::new(Shared{state:Mutex::new(state),cv:Condvar::new(),budget});
    let s=Arc::clone(&shared);let ctx=Context(ctx);
    let Ok(thread)=thread::Builder::new().name("rg-render".into()).stack_size(1024*1024).spawn(move||run(s,ops,ctx)) else{return ptr::null_mut()};
    let mut st=shared.state.lock().unwrap();
    while !st.ready {st=shared.cv.wait(st).unwrap();}
    let failed=st.failed;drop(st);
    if failed {let _=thread.join();return ptr::null_mut();}
    Box::into_raw(Box::new(RgQueue{shared,thread:Some(thread)}))
}
#[no_mangle]
pub unsafe extern "C" fn rg_queue_submit(q:*mut RgQueue,op:c_uint,payload:*const c_void,bytes:usize,ticket:*mut u64)->c_int{
    let Some(q)=q.as_ref() else{return 0};
    let s=&q.shared;
    if ticket.is_null()||payload.is_null()||bytes==0||bytes>s.budget{return 0;}
    let mut st=s.state.lock().unwrap();
    while !st.stopping&&(st.entries.len()==64||bytes>s.budget-st.used){st=s.cv.wait(st).unwrap();}
    if st.stopping||st.issued==u64::MAX{return 0;}
    let Some(data)=Payload::copy(payload,bytes) else{return 0};
    st.issued+=1;let id=st.issued;
    st.entries.push_back(Entry{op,data,ticket:id});
    st.used+=bytes;st.peak=st.peak.max(st.used);
    *ticket=id;s.cv.notify_all();1
}
#[no_mangle]
pub unsafe extern "C" fn rg_queue_wait(q:*mut RgQueue,ticket:u64)->c_int{
    let Some(q)=q.as_ref() else{return 0};let s=&q.shared;
    let mut st=s.state.lock().unwrap();
    if ticket==0||ticket>st.issued{return 0;}
    while st.completed<ticket&&!st.failed&&!st.done{st=s.cv.wait(st).unwrap();}
    (st.completed>=ticket) as c_int
}
#[no_mangle]
pub unsafe extern "C" fn rg_queue_peak(q:*mut RgQueue)->usize{
    q.as_ref().map_or(0,|q|q.shared.state.lock().unwrap().peak)
}
#[no_mangle]
pub unsafe extern "C" fn rg_queue_stop(q:*mut RgQueue){
    if let Some(q)=q.as_ref(){let mut st=q.shared.state.lock().unwrap();st.stopping=true;q.shared.cv.notify_all();}
}
#[no_mangle]
pub unsafe extern "C" fn rg_queue_close(q:*mut RgQueue)->c_int{
    if q.is_null(){return 0;}
    // The owner must join all producers/waiters before this call, as in the C implementation.
    rg_queue_stop(q);let mut q=Box::from_raw(q);
    let joined=q.thread.take().unwrap().join().is_ok();
    let ok=joined&&!q.shared.state.lock().unwrap().failed;
    ok as c_int
}
#[cfg(test)]
mod tests {
    use super::*;
    unsafe extern "C" fn init(_: *mut c_void)->c_int{1}
    unsafe extern "C" fn fail_init(_: *mut c_void)->c_int{0}
    unsafe extern "C" fn execute(ctx:*mut c_void,op:c_uint,p:*const c_void,n:usize)->c_int{
        let expected=&mut *ctx.cast::<u64>();
        if op!=1||n!=8||*p.cast::<u64>()!=*expected{return 0;}
        *expected+=1;1
    }
    unsafe extern "C" fn cleanup(_: *mut c_void){}
    #[test] fn fifo_and_budget(){unsafe{
        let mut count=0u64;
        let q=rg_queue_open(24,RgQueueOps{init:Some(init),execute:Some(execute),cleanup:Some(cleanup)},(&mut count as *mut u64).cast());
        assert!(!q.is_null());let mut ticket=0;
        for mut i in 0..128u64{
            assert_eq!(rg_queue_submit(q,1,(&i as *const u64).cast(),8,&mut ticket),1);
            i=u64::MAX;std::hint::black_box(i);
        }
        assert_eq!(rg_queue_wait(q,ticket),1);assert!(rg_queue_peak(q)<=24);
        rg_queue_stop(q);assert_eq!(rg_queue_close(q),1);assert_eq!(count,128);
    }}
    #[test] fn failed_initialization(){unsafe{
        assert!(rg_queue_open(8,RgQueueOps{init:Some(fail_init),execute:Some(execute),cleanup:Some(cleanup)},ptr::null_mut()).is_null());
    }}
    #[test] fn sticky_failure(){unsafe{
        let mut count=0u64;let q=rg_queue_open(8,RgQueueOps{init:Some(init),execute:Some(execute),cleanup:Some(cleanup)},(&mut count as *mut u64).cast());
        assert!(!q.is_null());let mut ticket=0;
        let value=1u64;assert_eq!(rg_queue_submit(q,1,(&value as *const u64).cast(),8,&mut ticket),1);
        assert_eq!(rg_queue_wait(q,ticket),0);assert_eq!(rg_queue_close(q),0);
    }}
}
