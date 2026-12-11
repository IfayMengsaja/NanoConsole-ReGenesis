//! Seekable lossless asset storage, with fixed-size buffers and an on-disk index.
//! Original files remain authoritative. Not yet connected to commercial engines.
use std::io::{self, Read, Seek, SeekFrom, Write};
use std::os::raw::{c_int, c_uint, c_ulong};

pub const CHUNK: usize = 256 * 1024;
const MAGIC: &[u8; 8] = b"RGPKv001";
const HEADER: u64 = 16;
const ENTRY: u64 = 16;
const MAX_BYTES: u64 = 128 * 1024 * 1024 * 1024;
#[link(name = "z")]
extern "C" {
    fn compressBound(n: c_ulong) -> c_ulong;
    fn compress2(dst: *mut u8, n: *mut c_ulong, src: *const u8, src_n: c_ulong, level: c_int) -> c_int;
    fn uncompress(dst: *mut u8, n: *mut c_ulong, src: *const u8, src_n: c_ulong) -> c_int;
    fn crc32(crc: c_ulong, src: *const u8, n: c_uint) -> c_ulong;
}
fn invalid(msg: &'static str) -> io::Error { io::Error::new(io::ErrorKind::InvalidData, msg) }
fn count(n: u64) -> u64 { n.div_ceil(CHUNK as u64) }
fn raw_len(n: u64, i: u64) -> usize { (n - i * CHUNK as u64).min(CHUNK as u64) as usize }
fn data_start(n: u64) -> u64 { HEADER + count(n) * ENTRY }
fn crc(bytes: &[u8]) -> u32 { unsafe { crc32(0, bytes.as_ptr(), bytes.len() as c_uint) as u32 } }
fn read_u64(r: &mut impl Read) -> io::Result<u64> { let mut b=[0;8]; r.read_exact(&mut b)?; Ok(u64::from_le_bytes(b)) }
fn read_u32(r: &mut impl Read) -> io::Result<u32> { let mut b=[0;4]; r.read_exact(&mut b)?; Ok(u32::from_le_bytes(b)) }
fn entry(r: &mut (impl Read + Seek), i: u64) -> io::Result<(u64, usize, u32)> {
    r.seek(SeekFrom::Start(HEADER + i * ENTRY))?;
    Ok((read_u64(r)?, read_u32(r)? as usize, read_u32(r)?))
}

/// Encode from an immutable input of known length into a NEW, empty output.
/// Compression is independent per block; incompressible blocks stay raw.
pub fn pack(src: &mut impl Read, dst: &mut (impl Write + Seek), len: u64) -> io::Result<()> {
    if len > MAX_BYTES || dst.seek(SeekFrom::End(0))? != 0 { return Err(invalid("oversize input or nonempty output")); }
    dst.write_all(MAGIC)?;
    dst.write_all(&len.to_le_bytes())?;
    let mut raw = vec![0u8; CHUNK];
    let mut compressed = vec![0u8; unsafe { compressBound(CHUNK as c_ulong) } as usize];
    let mut next = data_start(len);
    for i in 0..count(len) {
        let n=raw_len(len,i);
        src.read_exact(&mut raw[..n])?;
        let mut size=compressed.len() as c_ulong;
        let rc=unsafe { compress2(compressed.as_mut_ptr(), &mut size, raw.as_ptr(), n as c_ulong, 3) };
        if rc != 0 { return Err(invalid("zlib compression failed")); }
        let bytes=if (size as usize)<n { &compressed[..size as usize] } else { &raw[..n] };
        dst.seek(SeekFrom::Start(next))?;
        dst.write_all(bytes)?;
        dst.seek(SeekFrom::Start(HEADER+i*ENTRY))?;
        dst.write_all(&next.to_le_bytes())?;
        dst.write_all(&(bytes.len() as u32).to_le_bytes())?;
        dst.write_all(&crc(&raw[..n]).to_le_bytes())?;
        next+=bytes.len() as u64;
    }
    if src.read(&mut [0;1])? != 0 { return Err(invalid("input length changed")); }
    dst.seek(SeekFrom::Start(next))?;
    dst.flush()
}

pub struct AssetPack<R> {
    source: R,
    len: u64,
    file_len: u64,
    encoded: Vec<u8>,
    decoded: Vec<u8>,
    cached: Option<u64>,
}
impl<R: Read+Seek> AssetPack<R> {
    /// Validate the entire index without loading it into memory.
    pub fn open(mut source: R) -> io::Result<Self> {
        let file_len=source.seek(SeekFrom::End(0))?;
        source.seek(SeekFrom::Start(0))?;
        let mut magic=[0;8]; source.read_exact(&mut magic)?;
        if &magic != MAGIC { return Err(invalid("bad RGPK magic")); }
        let len=read_u64(&mut source)?;
        if len>MAX_BYTES || data_start(len)>file_len { return Err(invalid("bad archive length")); }
        let mut next=data_start(len);
        for i in 0..count(len) {
            let (offset, size, _)=entry(&mut source,i)?;
            if offset!=next || size==0 || size>raw_len(len,i) { return Err(invalid("invalid block index")); }
            next=next.checked_add(size as u64).ok_or_else(||invalid("index overflow"))?;
            if next>file_len { return Err(invalid("truncated block")); }
        }
        if next!=file_len { return Err(invalid("unexpected trailing bytes")); }
        Ok(Self { source, len, file_len, encoded:Vec::new(), decoded:Vec::new(), cached:None })
    }
    pub fn len(&self) -> u64 { self.len }
    pub fn is_empty(&self) -> bool { self.len==0 }
    fn load(&mut self,i:u64) -> io::Result<()> {
        if self.cached==Some(i) { return Ok(()); }
        self.cached=None;
        let (offset,size,checksum)=entry(&mut self.source,i)?;
        let n=raw_len(self.len,i);
        if offset<data_start(self.len) || size==0 || size>n || offset.checked_add(size as u64).is_none_or(|end|end>self.file_len) {
            return Err(invalid("invalid block"));
        }
        self.source.seek(SeekFrom::Start(offset))?;
        // Allocate only when a block is actually requested.
        self.decoded.resize(n,0);
        if size==n {
            self.source.read_exact(&mut self.decoded[..n])?;
        } else {
            self.encoded.resize(size,0);
            self.source.read_exact(&mut self.encoded[..size])?;
            let mut out=n as c_ulong;
            let rc=unsafe { uncompress(self.decoded.as_mut_ptr(), &mut out, self.encoded.as_ptr(), size as c_ulong) };
            if rc!=0 || out as usize!=n { return Err(invalid("bad compressed block")); }
        }
        if crc(&self.decoded[..n])!=checksum { return Err(invalid("block checksum mismatch")); }
        self.cached=Some(i);
        Ok(())
    }
    /// Reads at most dst.len() bytes, stopping at EOF. No allocation per read.
    /// A failed multi-block read may have written a prefix; discard it on error.
    pub fn read_at(&mut self,offset:u64,dst:&mut [u8]) -> io::Result<usize> {
        let mut pos=offset;
        let mut written=0;
        while pos<self.len && written<dst.len() {
            let i=pos/CHUNK as u64;
            self.load(i)?;
            let start=(pos%CHUNK as u64) as usize;
            let n=(raw_len(self.len,i)-start).min(dst.len()-written);
            dst[written..written+n].copy_from_slice(&self.decoded[start..start+n]);
            written+=n; pos+=n as u64;
        }
        Ok(written)
    }
    pub fn extract(&mut self, dst: &mut impl Write) -> io::Result<()> {
        let mut buf=vec![0;CHUNK];
        let mut offset=0;
        while offset<self.len {
            let n=self.read_at(offset,&mut buf)?;
            dst.write_all(&buf[..n])?;
            offset+=n as u64;
        }
        dst.flush()
    }
    /// Compare every decoded byte against the unchanged original.
    pub fn verify(&mut self, original: &mut impl Read) -> io::Result<()> {
        let mut a=vec![0;CHUNK]; let mut b=vec![0;CHUNK];
        let mut offset=0;
        while offset<self.len {
            let n=self.read_at(offset,&mut a)?;
            original.read_exact(&mut b[..n])?;
            if a[..n]!=b[..n] { return Err(invalid("original differs")); }
            offset+=n as u64;
        }
        if original.read(&mut [0;1])?!=0 { return Err(invalid("original length differs")); }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Cursor;
    fn encoded(data:&[u8])->Vec<u8> {
        let mut out=Cursor::new(Vec::new());
        pack(&mut Cursor::new(data),&mut out,data.len() as u64).unwrap();
        out.into_inner()
    }
    #[test] fn roundtrip_and_random_read() {
        let mut data=vec![0x42;CHUNK*2+37];
        let mut rng=123456789u32;
        for b in &mut data[CHUNK..2*CHUNK] { rng^=rng<<13; rng^=rng>>17; rng^=rng<<5; *b=rng as u8; }
        let bytes=encoded(&data);
        assert!(bytes.len()<data.len());
        let mut p=AssetPack::open(Cursor::new(bytes)).unwrap();
        let mut range=[0;64];
        assert_eq!(p.read_at(CHUNK as u64-17,&mut range).unwrap(),64);
        assert_eq!(&range[..],&data[CHUNK-17..CHUNK+47]);
        assert_eq!(p.read_at(data.len() as u64-3,&mut range).unwrap(),3);
        assert_eq!(p.read_at(u64::MAX,&mut range).unwrap(),0);
        p.verify(&mut Cursor::new(&data)).unwrap();
        let mut restored=Vec::new(); p.extract(&mut restored).unwrap(); assert_eq!(restored,data);
    }
    #[test] fn corrupt_and_truncated() {
        let bytes=encoded(&vec![1;CHUNK]);
        let mut bad=bytes.clone(); bad[28]^=1; // checksum, not structural index
        let mut p=AssetPack::open(Cursor::new(bad)).unwrap();
        assert!(p.read_at(0,&mut [0;1]).is_err());
        assert!(AssetPack::open(Cursor::new(&bytes[..bytes.len()-1])).is_err());
        let mut bad=bytes.clone();bad[16]^=1;
        assert!(AssetPack::open(Cursor::new(bad)).is_err());
        let mut bad=bytes;bad.push(0);
        assert!(AssetPack::open(Cursor::new(bad)).is_err());
    }
    #[test] fn empty_and_changed_source() {
        let mut p=AssetPack::open(Cursor::new(encoded(&[]))).unwrap();
        assert!(p.is_empty()); assert!(p.verify(&mut Cursor::new([1])).is_err());
        assert!(pack(&mut Cursor::new([1]),&mut Cursor::new(Vec::new()),0).is_err());
        assert!(pack(&mut Cursor::new([1]),&mut Cursor::new(Vec::new()),2).is_err());
        assert!(pack(&mut Cursor::new([]),&mut Cursor::new(vec![1]),0).is_err());
    }
}
