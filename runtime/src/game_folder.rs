//! Validate a user-owned NFS III game folder before the private static-recompilation step.
//! Only the Modern Patch v1.6.1 executable is hashed; game assets are never copied or cached here.
use std::{
    ffi::{c_char, CStr},
    fs::{self, File},
    io::{self, Read},
    path::Path,
};

pub const NFS3_EXE_BYTES: u64 = 1_698_304;
const NFS3_EXE_SHA1: [u8; 20] = [
    0x7c, 0xff, 0xde, 0xfe, 0xa7, 0x60, 0x42, 0xc5, 0xbd, 0xc2,
    0x9b, 0x3f, 0x44, 0xc9, 0x16, 0xce, 0x5f, 0xbf, 0xc8, 0x7c,
];

pub const NFS3_GAME_OK: i32 = 0;
pub const NFS3_GAME_BAD_PATH: i32 = 1;
pub const NFS3_GAME_BAD_ROOT: i32 = 2;
pub const NFS3_GAME_EXE_MISSING: i32 = 3;
pub const NFS3_GAME_EXE_SIZE: i32 = 4;
pub const NFS3_GAME_EXE_HASH: i32 = 5;
pub const NFS3_GAME_FEDATA_MISSING: i32 = 6;
pub const NFS3_GAME_GAMEDATA_MISSING: i32 = 7;
pub const NFS3_GAME_IO_ERROR: i32 = 8;

struct Sha1 {
    state: [u32; 5],
    bytes: u64,
    block: [u8; 64],
    used: usize,
}

impl Sha1 {
    fn new() -> Self {
        Self {
            state: [0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476, 0xc3d2e1f0],
            bytes: 0,
            block: [0; 64],
            used: 0,
        }
    }

    fn compress(&mut self, block: &[u8; 64]) {
        let mut w = [0u32; 80];
        for (i, word) in w.iter_mut().take(16).enumerate() {
            let at = i * 4;
            *word = u32::from_be_bytes([
                block[at], block[at + 1], block[at + 2], block[at + 3],
            ]);
        }
        for i in 16..80 {
            w[i] = (w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16]).rotate_left(1);
        }

        let [mut a, mut b, mut c, mut d, mut e] = self.state;
        for (i, word) in w.iter().enumerate() {
            let (f, k) = match i {
                0..=19 => ((b & c) | ((!b) & d), 0x5a827999),
                20..=39 => (b ^ c ^ d, 0x6ed9eba1),
                40..=59 => ((b & c) | (b & d) | (c & d), 0x8f1bbcdc),
                _ => (b ^ c ^ d, 0xca62c1d6),
            };
            let t = a.rotate_left(5)
                .wrapping_add(f)
                .wrapping_add(e)
                .wrapping_add(k)
                .wrapping_add(*word);
            e = d;
            d = c;
            c = b.rotate_left(30);
            b = a;
            a = t;
        }
        self.state[0] = self.state[0].wrapping_add(a);
        self.state[1] = self.state[1].wrapping_add(b);
        self.state[2] = self.state[2].wrapping_add(c);
        self.state[3] = self.state[3].wrapping_add(d);
        self.state[4] = self.state[4].wrapping_add(e);
    }

    fn update(&mut self, mut data: &[u8]) {
        self.bytes = self.bytes.wrapping_add(data.len() as u64);
        if self.used != 0 {
            let take = (64 - self.used).min(data.len());
            self.block[self.used..self.used + take].copy_from_slice(&data[..take]);
            self.used += take;
            data = &data[take..];
            if self.used == 64 {
                let block = self.block;
                self.compress(&block);
                self.used = 0;
            }
        }
        while data.len() >= 64 {
            let block: &[u8; 64] = data[..64].try_into().expect("fixed block");
            self.compress(block);
            data = &data[64..];
        }
        if !data.is_empty() {
            self.block[..data.len()].copy_from_slice(data);
            self.used = data.len();
        }
    }

    fn finish(mut self) -> [u8; 20] {
        let bit_len = self.bytes.wrapping_mul(8);
        self.block[self.used] = 0x80;
        self.used += 1;
        if self.used > 56 {
            self.block[self.used..].fill(0);
            let block = self.block;
            self.compress(&block);
            self.block = [0; 64];
            self.used = 0;
        }
        self.block[self.used..56].fill(0);
        self.block[56..64].copy_from_slice(&bit_len.to_be_bytes());
        let block = self.block;
        self.compress(&block);

        let mut out = [0u8; 20];
        for (i, word) in self.state.iter().enumerate() {
            out[i * 4..i * 4 + 4].copy_from_slice(&word.to_be_bytes());
        }
        out
    }
}

fn sha1_reader(reader: &mut impl Read) -> io::Result<[u8; 20]> {
    let mut hash = Sha1::new();
    let mut buffer = [0u8; 64 * 1024];
    loop {
        let n = reader.read(&mut buffer)?;
        if n == 0 {
            break;
        }
        hash.update(&buffer[..n]);
    }
    Ok(hash.finish())
}

fn sha1_file(path: &Path) -> io::Result<[u8; 20]> {
    sha1_reader(&mut File::open(path)?)
}

fn directory_is_real(path: &Path) -> bool {
    fs::symlink_metadata(path)
        .map(|m| m.file_type().is_dir())
        .unwrap_or(false)
}

fn validate_with(path: &Path, expected_size: u64, expected_sha1: [u8; 20]) -> i32 {
    if !directory_is_real(path) {
        return NFS3_GAME_BAD_ROOT;
    }

    let exe = path.join("nfs3.exe");
    let meta = match fs::symlink_metadata(&exe) {
        Ok(m) if m.file_type().is_file() => m,
        _ => return NFS3_GAME_EXE_MISSING,
    };
    if meta.len() != expected_size {
        return NFS3_GAME_EXE_SIZE;
    }
    match sha1_file(&exe) {
        Ok(actual) if actual == expected_sha1 => {}
        Ok(_) => return NFS3_GAME_EXE_HASH,
        Err(_) => return NFS3_GAME_IO_ERROR,
    }

    if !directory_is_real(&path.join("fedata")) {
        return NFS3_GAME_FEDATA_MISSING;
    }
    if !directory_is_real(&path.join("gamedata")) {
        return NFS3_GAME_GAMEDATA_MISSING;
    }
    NFS3_GAME_OK
}

/// Validate a full game folder copied into app-private storage.
/// The executable must match the pinned Modern Patch v1.6.1 build exactly.
#[no_mangle]
pub unsafe extern "C" fn rg_nfs3_validate_game_dir(path: *const c_char) -> i32 {
    if path.is_null() {
        return NFS3_GAME_BAD_PATH;
    }
    let raw = CStr::from_ptr(path);
    let path = match raw.to_str() {
        Ok(s) if !s.is_empty() => Path::new(s),
        _ => return NFS3_GAME_BAD_PATH,
    };
    validate_with(path, NFS3_EXE_BYTES, NFS3_EXE_SHA1)
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::{
        fs,
        path::PathBuf,
        sync::atomic::{AtomicU64, Ordering},
    };

    static NEXT: AtomicU64 = AtomicU64::new(0);

    struct Temp(PathBuf);
    impl Temp {
        fn new() -> Self {
            let id = NEXT.fetch_add(1, Ordering::Relaxed);
            let path = std::env::temp_dir().join(format!(
                "regenesis-nfs3-validation-{}-{id}",
                std::process::id()
            ));
            fs::create_dir_all(&path).unwrap();
            Self(path)
        }
    }
    impl Drop for Temp {
        fn drop(&mut self) {
            let _ = fs::remove_dir_all(&self.0);
        }
    }

    fn fixture() -> (Temp, Vec<u8>) {
        let temp = Temp::new();
        fs::create_dir(temp.0.join("fedata")).unwrap();
        fs::create_dir(temp.0.join("gamedata")).unwrap();
        let bytes = b"synthetic test executable, not a game".to_vec();
        fs::write(temp.0.join("nfs3.exe"), &bytes).unwrap();
        (temp, bytes)
    }

    fn digest(bytes: &[u8]) -> [u8; 20] {
        let mut hash = Sha1::new();
        hash.update(bytes);
        hash.finish()
    }

    #[test]
    fn sha1_known_vectors_and_stream_boundaries() {
        assert_eq!(
            digest(b""),
            [0xda,0x39,0xa3,0xee,0x5e,0x6b,0x4b,0x0d,0x32,0x55,
             0xbf,0xef,0x95,0x60,0x18,0x90,0xaf,0xd8,0x07,0x09]
        );
        assert_eq!(
            digest(b"abc"),
            [0xa9,0x99,0x3e,0x36,0x47,0x06,0x81,0x6a,0xba,0x3e,
             0x25,0x71,0x78,0x50,0xc2,0x6c,0x9c,0xd0,0xd8,0x9d]
        );
        let data = vec![0x5au8; 131_117];
        let mut reader = &data[..];
        let streamed = sha1_reader(&mut reader).unwrap();
        assert_eq!(streamed, digest(&data));
    }

    #[test]
    fn accepts_only_the_exact_expected_executable_and_layout() {
        let (temp, bytes) = fixture();
        assert_eq!(
            validate_with(&temp.0, bytes.len() as u64, digest(&bytes)),
            NFS3_GAME_OK
        );
    }

    #[test]
    fn rejects_wrong_executable_hash_and_size() {
        let (temp, bytes) = fixture();
        assert_eq!(
            validate_with(&temp.0, bytes.len() as u64, [0; 20]),
            NFS3_GAME_EXE_HASH
        );
        assert_eq!(
            validate_with(&temp.0, bytes.len() as u64 + 1, digest(&bytes)),
            NFS3_GAME_EXE_SIZE
        );
    }

    #[test]
    fn rejects_missing_game_data_directories() {
        let (temp, bytes) = fixture();
        fs::remove_dir_all(temp.0.join("fedata")).unwrap();
        assert_eq!(
            validate_with(&temp.0, bytes.len() as u64, digest(&bytes)),
            NFS3_GAME_FEDATA_MISSING
        );
    }

    #[test]
    fn rejects_missing_or_symlink_executable() {
        let (temp, _) = fixture();
        fs::remove_file(temp.0.join("nfs3.exe")).unwrap();
        assert_eq!(
            validate_with(&temp.0, 0, [0; 20]),
            NFS3_GAME_EXE_MISSING
        );
    }

    #[test]
    fn ffi_rejects_null_path() {
        assert_eq!(
            unsafe { rg_nfs3_validate_game_dir(std::ptr::null()) },
            NFS3_GAME_BAD_PATH
        );
    }
}
