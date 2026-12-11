//! Read-only virtual directory over RGPK packs: one manifest maps logical paths to packed files.
//! Original bytes are never altered; every packed file is verified against its source at pack time
//! and length-checked again when opened. Lookup is ASCII case-insensitive, like the Windows games
//! this is meant for. Writes (saves, configs) stay on the real filesystem and are not handled here.
use crate::{asset_pack::{pack, AssetPack}, asset_reader::Reader};
use std::{collections::HashMap, ffi::{CStr, OsStr}, fs::{self, File}, io::{self, Write},
    os::{raw::c_char, unix::ffi::OsStrExt}, path::{Path, PathBuf}};

pub const MANIFEST: &str = "index.rgv";
const MAGIC_LINE: &str = "RGVv001";
const MAX_MANIFEST: u64 = 256 * 1024 * 1024;
const MAX_ENTRIES: usize = 1_000_000;

fn bad(msg: &'static str) -> io::Error { io::Error::new(io::ErrorKind::InvalidData, msg) }

/// Relative '/'-separated path with no empty, "." or ".." segments, no backslash and no NUL.
fn relative(path: &str) -> bool {
    !path.is_empty() && !path.contains('\0') && !path.contains('\\') && !path.starts_with('/')
        && path.split('/').all(|s| !s.is_empty() && s != "." && s != "..")
}
/// Canonical lookup key (ASCII lower case), or None for an unsafe path.
pub fn key(path: &str) -> Option<String> {
    if relative(path) { Some(path.to_ascii_lowercase()) } else { None }
}

struct Entry { len: u64, pack: String }
pub struct Vfs { root: PathBuf, files: HashMap<String, Entry> }

impl Vfs {
    pub fn open(root: &Path) -> io::Result<Self> {
        let manifest = root.join(MANIFEST);
        let meta = fs::symlink_metadata(&manifest)?;
        if !meta.file_type().is_file() || meta.len() > MAX_MANIFEST { return Err(bad("bad manifest file")); }
        let text = fs::read_to_string(&manifest)?;
        let mut lines = text.lines();
        if lines.next() != Some(MAGIC_LINE) { return Err(bad("not an RGV manifest")); }
        let mut files = HashMap::new();
        for line in lines {
            if line.is_empty() { continue; }
            let mut f = line.splitn(3, '\t');
            let (len, pack, logical) = match (f.next(), f.next(), f.next()) {
                (Some(a), Some(b), Some(c)) => (a, b, c), _ => return Err(bad("malformed manifest line")) };
            let len: u64 = len.parse().map_err(|_| bad("bad length"))?;
            if !relative(pack) { return Err(bad("unsafe pack path")); }
            let k = key(logical).ok_or_else(|| bad("unsafe logical path"))?;
            if files.len() >= MAX_ENTRIES { return Err(bad("too many entries")); }
            if files.insert(k, Entry { len, pack: pack.to_string() }).is_some() { return Err(bad("duplicate path after case folding")); }
        }
        Ok(Self { root: root.to_path_buf(), files })
    }
    pub fn len(&self) -> usize { self.files.len() }
    pub fn is_empty(&self) -> bool { self.files.is_empty() }
    /// Logical size of a file, or None when missing or the path is unsafe.
    pub fn size(&self, path: &str) -> Option<u64> { self.files.get(&key(path)?).map(|e| e.len) }
    pub(crate) fn open_file(&self, path: &str) -> io::Result<Reader> {
        let e = key(path).and_then(|k| self.files.get(&k)).ok_or_else(|| io::Error::from(io::ErrorKind::NotFound))?;
        let r = Reader::open(&self.root.join(&e.pack), true)?;
        if r.len() != e.len { return Err(bad("pack length differs from manifest")); }
        Ok(r)
    }
}

fn walk(base: &Path, dir: &Path, out: &mut Vec<(String, PathBuf)>) -> io::Result<()> {
    for item in fs::read_dir(dir)? {
        let path = item?.path();
        let t = fs::symlink_metadata(&path)?.file_type();
        if t.is_dir() { walk(base, &path, out)?; }
        else if t.is_file() {
            let rel = path.strip_prefix(base).map_err(|_| bad("path outside source"))?;
            let rel = rel.to_str().ok_or_else(|| bad("non UTF-8 file name"))?.replace(std::path::MAIN_SEPARATOR, "/");
            if !relative(&rel) || rel.contains('\t') || rel.contains('\n') { return Err(bad("file name cannot be stored")); }
            out.push((rel, path));
        } else { return Err(bad("symlink or special file in source")); }
    }
    Ok(())
}
fn sorted_files(src: &Path) -> io::Result<Vec<(String, PathBuf)>> {
    let mut v = Vec::new();
    walk(src, src, &mut v)?;
    v.sort();
    Ok(v)
}

/// Pack every regular file under `src` into NEW directory `dst`, verifying each against its source.
/// Empty directories are not stored. Returns the number of files.
pub fn pack_dir(src: &Path, dst: &Path) -> io::Result<usize> {
    let files = sorted_files(src)?;
    fs::create_dir_all(dst.join("packs"))?;
    if fs::read_dir(dst.join("packs"))?.next().is_some() || dst.join(MANIFEST).exists() { return Err(bad("destination is not empty")); }
    let mut manifest = format!("{}\n", MAGIC_LINE);
    for (i, (rel, path)) in files.iter().enumerate() {
        let name = format!("packs/{:08}.rgpk", i);
        let mut source = File::open(path)?;
        let len = source.metadata()?.len();
        let mut out = fs::OpenOptions::new().read(true).write(true).create_new(true).open(dst.join(&name))?;
        pack(&mut source, &mut out, len)?;
        out.sync_all()?;
        drop(out);
        AssetPack::open(File::open(dst.join(&name))?)?.verify(&mut File::open(path)?)?;
        manifest.push_str(&format!("{}\t{}\t{}\n", len, name, rel));
    }
    let mut m = fs::OpenOptions::new().write(true).create_new(true).open(dst.join(MANIFEST))?;
    m.write_all(manifest.as_bytes())?;
    m.sync_all()?;
    Ok(files.len())
}

/// Check that `packed` holds exactly the files under `src`, byte for byte.
pub fn verify_dir(packed: &Path, src: &Path) -> io::Result<usize> {
    let vfs = Vfs::open(packed)?;
    let files = sorted_files(src)?;
    if files.len() != vfs.len() { return Err(bad("file count differs")); }
    for (rel, path) in &files {
        let e = key(rel).and_then(|k| vfs.files.get(&k)).ok_or_else(|| bad("file missing from pack"))?;
        AssetPack::open(File::open(packed.join(&e.pack))?)?.verify(&mut File::open(path)?)?;
    }
    Ok(files.len())
}

// ---- C ABI. A reader returned by rg_vfs_open_file is a normal RgAssetReader: use rg_asset_read_at/size/close. ----

/// Null on error. Safety: root is a valid nul-terminated string.
#[no_mangle]
pub unsafe extern "C" fn rg_vfs_open(root: *const c_char) -> *mut Vfs {
    if root.is_null() { return std::ptr::null_mut(); }
    let p = Path::new(OsStr::from_bytes(CStr::from_ptr(root).to_bytes()));
    match Vfs::open(p) { Ok(v) => Box::into_raw(Box::new(v)), Err(_) => std::ptr::null_mut() }
}
#[no_mangle]
pub unsafe extern "C" fn rg_vfs_count(v: *const Vfs) -> usize { if v.is_null() { 0 } else { (*v).len() } }
/// 0 and *out set when found; -1 when missing, unsafe or on bad arguments.
#[no_mangle]
pub unsafe extern "C" fn rg_vfs_file_size(v: *const Vfs, path: *const c_char, out: *mut u64) -> i32 {
    if v.is_null() || path.is_null() || out.is_null() { return -1; }
    match CStr::from_ptr(path).to_str().ok().and_then(|p| (*v).size(p)) { Some(n) => { out.write(n); 0 }, None => -1 }
}
/// Null on error (missing, corrupt, handle limit). Close with rg_asset_close.
#[no_mangle]
pub unsafe extern "C" fn rg_vfs_open_file(v: *const Vfs, path: *const c_char) -> *mut Reader {
    if v.is_null() || path.is_null() { return std::ptr::null_mut(); }
    let Ok(p) = CStr::from_ptr(path).to_str() else { return std::ptr::null_mut() };
    match (*v).open_file(p) { Ok(r) => Box::into_raw(Box::new(r)), Err(_) => std::ptr::null_mut() }
}
#[no_mangle]
pub unsafe extern "C" fn rg_vfs_close(v: *mut Vfs) { if !v.is_null() { drop(Box::from_raw(v)); } }

#[cfg(test)]
mod tests {
    use super::*;
    use std::{env, process, time::{SystemTime, UNIX_EPOCH}};

    fn tmp(name: &str) -> PathBuf {
        let n = SystemTime::now().duration_since(UNIX_EPOCH).unwrap().as_nanos();
        let p = env::temp_dir().join(format!("rgvfs-{}-{}-{}", name, process::id(), n));
        fs::create_dir_all(&p).unwrap();
        p
    }
    fn sample(len: usize, seed: u8) -> Vec<u8> {
        (0..len).map(|i| if i % 5000 < 2500 { seed } else { (i as u32).wrapping_mul(2654435761) as u8 }).collect()
    }
    fn read_all(r: &mut Reader) -> Vec<u8> {
        let mut v = vec![0u8; r.len() as usize];
        let mut off = 0;
        while off < v.len() { let n = r.read_at(off as u64, &mut v[off..]).unwrap(); assert!(n > 0); off += n; }
        v
    }
    fn fixture() -> (PathBuf, PathBuf, Vec<u8>) {
        let src = tmp("src");
        fs::create_dir_all(src.join("Data/Cars")).unwrap();
        let big = sample(700_000, 7);
        fs::write(src.join("Data/Cars/Car.BIN"), &big).unwrap();
        fs::write(src.join("README.TXT"), b"hello").unwrap();
        fs::write(src.join("empty.dat"), b"").unwrap();
        let dst = tmp("dst");
        assert_eq!(pack_dir(&src, &dst).unwrap(), 3);
        (src, dst, big)
    }

    #[test]
    fn key_rules() {
        assert_eq!(key("Data/Car.BIN").as_deref(), Some("data/car.bin"));
        for bad in ["", "/a", "a/../b", "a//b", "a\\b", ".", "a/.", "a\0b"] { assert!(key(bad).is_none(), "{bad:?}"); }
    }
    #[test]
    fn roundtrip_case_insensitive_and_exact_bytes() {
        let (src, dst, big) = fixture();
        let vfs = Vfs::open(&dst).unwrap();
        assert_eq!(vfs.len(), 3);
        assert_eq!(vfs.size("DATA/cars/car.bin"), Some(big.len() as u64));
        let mut r = vfs.open_file("DATA/cars/car.bin").unwrap();
        assert_eq!(read_all(&mut r), big);
        drop(r);
        assert_eq!(read_all(&mut vfs.open_file("readme.txt").unwrap()), b"hello");
        assert_eq!(vfs.open_file("empty.dat").unwrap().len(), 0);
        assert!(vfs.open_file("missing.bin").is_err());
        assert!(vfs.open_file("../README.TXT").is_err());
        assert_eq!(verify_dir(&dst, &src).unwrap(), 3);
    }
    #[test]
    fn verify_detects_changed_source() {
        let (src, dst, _) = fixture();
        fs::write(src.join("README.TXT"), b"hellO").unwrap();
        assert!(verify_dir(&dst, &src).is_err());
    }
    #[test]
    fn manifest_attacks_are_rejected() {
        let (_, dst, _) = fixture();
        let good = fs::read_to_string(dst.join(MANIFEST)).unwrap();
        let write = |text: String| fs::write(dst.join(MANIFEST), text).unwrap();
        write(format!("{}1\tpacks/00000000.rgpk\tA/x\n1\tpacks/00000001.rgpk\ta/X\n", MAGIC_LINE));
        assert!(Vfs::open(&dst).is_err(), "case-fold duplicate");
        write(format!("{}1\t../outside\tx\n", MAGIC_LINE));
        assert!(Vfs::open(&dst).is_err(), "pack path traversal");
        write(format!("{}1\tpacks/00000000.rgpk\t../x\n", MAGIC_LINE));
        assert!(Vfs::open(&dst).is_err(), "logical traversal");
        write("WRONG\n".to_string());
        assert!(Vfs::open(&dst).is_err(), "bad magic");
        write(good.replacen("\t", "9\t", 1));
        let vfs = Vfs::open(&dst).unwrap();
        let first = good.lines().nth(1).unwrap().rsplit('\t').next().unwrap().to_string();
        assert!(vfs.open_file(&first).is_err(), "length mismatch");
    }
    #[test]
    fn corrupt_pack_fails_instead_of_returning_wrong_bytes() {
        let (_, dst, big) = fixture();
        let vfs = Vfs::open(&dst).unwrap();
        let manifest = fs::read_to_string(dst.join(MANIFEST)).unwrap();
        let line = manifest.lines().find(|l| l.ends_with("Data/Cars/Car.BIN")).unwrap();
        let pack_path = dst.join(line.split('\t').nth(1).unwrap());
        let mut bytes = fs::read(&pack_path).unwrap();
        let at = bytes.len() - 10;
        bytes[at] ^= 0xFF;
        fs::write(&pack_path, bytes).unwrap();
        let mut r = vfs.open_file("data/cars/car.bin").unwrap();
        let mut out = vec![0u8; big.len()];
        let mut failed = false;
        let mut off = 0;
        while off < out.len() { match r.read_at(off as u64, &mut out[off..]) { Ok(n) if n > 0 => off += n, _ => { failed = true; break; } } }
        assert!(failed || out != big, "corruption must not pass silently");
        assert!(failed, "CRC must reject the damaged block");
    }
    #[test]
    fn pack_dir_refuses_nonempty_destination() {
        let (src, dst, _) = fixture();
        assert!(pack_dir(&src, &dst).is_err());
    }
}
