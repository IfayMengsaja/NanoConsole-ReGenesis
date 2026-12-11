//! Read-only C ABI for immutable local raw files or explicitly selected RGPK packs.
//! Each handle belongs to one caller/thread. Eight live handles process-wide.
use crate::asset_pack::AssetPack;
use std::{ffi::{CStr, OsStr}, fs::{self, File}, io::{self, Read, Seek, SeekFrom},
    os::{raw::c_char, unix::ffi::OsStrExt}, path::Path,
    sync::atomic::{AtomicUsize, Ordering}};

const MAX_HANDLES: usize = 8;
static LIVE: AtomicUsize = AtomicUsize::new(0);
struct Slot;
impl Slot {
    fn take() -> Option<Self> {
        LIVE.fetch_update(Ordering::AcqRel, Ordering::Acquire,
            |n| if n < MAX_HANDLES { Some(n+1) } else { None }).ok().map(|_| Self)
    }
}
impl Drop for Slot {
    fn drop(&mut self) { LIVE.fetch_sub(1, Ordering::AcqRel); }
}
enum Source { Raw(File), Packed(AssetPack<File>) }
pub struct Reader { source: Source, length: u64, _slot: Slot }

impl Reader {
    pub(crate) fn open(path: &Path, packed: bool) -> io::Result<Self> {
        // Inputs are private, immutable regular files, not arbitrary device nodes.
        if !fs::symlink_metadata(path)?.file_type().is_file() {
            return Err(io::Error::new(io::ErrorKind::InvalidInput,"not a regular file"));
        }
        let slot=Slot::take().ok_or_else(||io::Error::other("asset handle limit"))?;
        let file=File::open(path)?;
        let meta=file.metadata()?;
        if !meta.is_file() { return Err(io::Error::other("not a regular file")); }
        let (source,length)=if packed {
            let p=AssetPack::open(file)?;
            let len=p.len();
            (Source::Packed(p),len)
        } else { (Source::Raw(file),meta.len()) };
        Ok(Self{source,length,_slot:slot})
    }
    pub(crate) fn len(&self) -> u64 { self.length }
    pub(crate) fn read_at(&mut self, offset:u64, out:&mut [u8]) -> io::Result<usize> {
        let n=self.length.saturating_sub(offset).min(out.len() as u64) as usize;
        if n==0 { return Ok(0); }
        match &mut self.source {
            Source::Raw(file)=>{ file.seek(SeekFrom::Start(offset))?; file.read_exact(&mut out[..n])?; Ok(n) },
            Source::Packed(pack)=>pack.read_at(offset,&mut out[..n]),
        }
    }
}

/// Null on error, including invalid mode, missing input or handle limit.
/// Safety: path must be a valid nul-terminated string. No concurrent access
/// to a handle. Caller must close exactly once and keep file immutable.
#[no_mangle]
pub unsafe extern "C" fn rg_asset_open(path:*const c_char, mode:u32) -> *mut Reader {
    if path.is_null() || mode>1 { return std::ptr::null_mut(); }
    let path=Path::new(OsStr::from_bytes(CStr::from_ptr(path).to_bytes()));
    match Reader::open(path,mode==1) {
        Ok(reader)=>Box::into_raw(Box::new(reader)),
        Err(_)=>std::ptr::null_mut(),
    }
}
#[no_mangle]
pub unsafe extern "C" fn rg_asset_size(handle:*const Reader, out:*mut u64) -> i32 {
    if handle.is_null() || out.is_null() { return -1; }
    out.write((*handle).length); 0
}
/// Returns bytes read, zero at EOF, -1 on failure. Discard output on failure.
/// Destination must be valid for count bytes and disjoint from the handle.
#[no_mangle]
pub unsafe extern "C" fn rg_asset_read_at(handle:*mut Reader, offset:u64, dst:*mut u8, count:usize) -> i64 {
    if handle.is_null() || count>isize::MAX as usize { return -1; }
    if count==0 { return 0; }
    if dst.is_null() { return -1; }
    let out=std::slice::from_raw_parts_mut(dst,count);
    match (*handle).read_at(offset,out) { Ok(n)=>n as i64,Err(_)=>-1 }
}
#[no_mangle]
pub unsafe extern "C" fn rg_asset_close(handle:*mut Reader) {
    if !handle.is_null() { drop(Box::from_raw(handle)); }
}
