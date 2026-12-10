//! Validate an owner-supplied NFS III Modern Patch v1.6.1 game folder.
//! The expected executable SHA-256 is pinned to the upstream NFS3 importer.
//! Game data and translated code are never copied into tracked source.
use std::{
    ffi::{c_char, CStr},
    fs::{self, File},
    io::{self, Read},
    path::{Path, PathBuf},
};

pub const NFS3_EXE_SHA256: [u8; 32] = [
    0x24, 0x0a, 0x08, 0x3a, 0x78, 0xac, 0x3b, 0x83,
    0x6f, 0x0b, 0xdf, 0x3f, 0xe6, 0x43, 0xa1, 0xc6,
    0x56, 0x8c, 0x12, 0xee, 0xfa, 0x5a, 0x18, 0x6a,
    0x2f, 0x6e, 0xdd, 0x80, 0x85, 0x96, 0xdc, 0xa6,
];

pub const NFS3_GAME_OK: i32 = 0;
pub const NFS3_GAME_BAD_PATH: i32 = 1;
pub const NFS3_GAME_BAD_ROOT: i32 = 2;
pub const NFS3_GAME_EXE_MISSING: i32 = 3;
pub const NFS3_GAME_EXE_SIZE_RESERVED: i32 = 4;
pub const NFS3_GAME_EXE_HASH: i32 = 5;
pub const NFS3_GAME_FEDATA_MISSING: i32 = 6;
pub const NFS3_GAME_GAMEDATA_MISSING: i32 = 7;
pub const NFS3_GAME_IO_ERROR: i32 = 8;

struct Sha256 {
    state: [u32; 8],
    bytes: u64,
    block: [u8; 64],
    used: usize,
}

const K: [u32; 64] = [
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5,
    0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
    0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
    0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
    0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
    0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
    0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
];

impl Sha256 {
    fn new() -> Self {
        Self {
            state: [
                0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19,
            ],
            bytes: 0,
            block: [0; 64],
            used: 0,
        }
    }

    fn compress(&mut self, block: &[u8; 64]) {
        let mut w = [0u32; 64];
        for (i, word) in w.iter_mut().take(16).enumerate() {
            let at = i * 4;
            *word = u32::from_be_bytes([
                block[at], block[at + 1], block[at + 2], block[at + 3],
            ]);
        }
        for i in 16..64 {
            let x = w[i - 15];
            let y = w[i - 2];
            let s0 = x.rotate_right(7) ^ x.rotate_right(18) ^ (x >> 3);
            let s1 = y.rotate_right(17) ^ y.rotate_right(19) ^ (y >> 10);
            w[i] = w[i - 16]
                .wrapping_add(s0)
                .wrapping_add(w[i - 7])
                .wrapping_add(s1);
        }

        let [mut a, mut b, mut c, mut d, mut e, mut f, mut g, mut h] = self.state;
        for i in 0..64 {
            let sum1 = e.rotate_right(6) ^ e.rotate_right(11) ^ e.rotate_right(25);
            let choose = (e & f) ^ ((!e) & g);
            let t1 = h
                .wrapping_add(sum1)
                .wrapping_add(choose)
                .wrapping_add(K[i])
                .wrapping_add(w[i]);
            let sum0 = a.rotate_right(2) ^ a.rotate_right(13) ^ a.rotate_right(22);
            let majority = (a & b) ^ (a & c) ^ (b & c);
            let t2 = sum0.wrapping_add(majority);
            h = g;
            g = f;
            f = e;
            e = d.wrapping_add(t1);
            d = c;
            c = b;
            b = a;
            a = t1.wrapping_add(t2);
        }

        self.state[0] = self.state[0].wrapping_add(a);
        self.state[1] = self.state[1].wrapping_add(b);
        self.state[2] = self.state[2].wrapping_add(c);
        self.state[3] = self.state[3].wrapping_add(d);
        self.state[4] = self.state[4].wrapping_add(e);
        self.state[5] = self.state[5].wrapping_add(f);
        self.state[6] = self.state[6].wrapping_add(g);
        self.state[7] = self.state[7].wrapping_add(h);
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
            let block: &[u8; 64] = data[..64].try_into().expect("fixed SHA-256 block");
            self.compress(block);
            data = &data[64..];
        }
        if !data.is_empty() {
            self.block[..data.len()].copy_from_slice(data);
            self.used = data.len();
        }
    }

    fn finish(mut self) -> [u8; 32] {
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

        let mut out = [0u8; 32];
        for (i, word) in self.state.iter().enumerate() {
            out[i * 4..i * 4 + 4].copy_from_slice(&word.to_be_bytes());
        }
        out
    }
}

fn sha256_reader(reader: &mut impl Read) -> io::Result<[u8; 32]> {
    let mut hash = Sha256::new();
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

fn sha256_file(path: &Path) -> io::Result<[u8; 32]> {
    sha256_reader(&mut File::open(path)?)
}

fn directory_is_real(path: &Path) -> bool {
    fs::symlink_metadata(path)
        .map(|m| m.file_type().is_dir())
        .unwrap_or(false)
}

fn child_case_insensitive(root: &Path, name: &str) -> io::Result<Option<PathBuf>> {
    for entry in fs::read_dir(root)? {
        let entry = entry?;
        if entry.file_name().to_string_lossy().eq_ignore_ascii_case(name) {
            return Ok(Some(entry.path()));
        }
    }
    Ok(None)
}

fn validate_with(path: &Path, expected_sha256: [u8; 32]) -> i32 {
    if !directory_is_real(path) {
        return NFS3_GAME_BAD_ROOT;
    }

    let exe = match child_case_insensitive(path, "nfs3.exe") {
        Ok(Some(p)) => p,
        Ok(None) => return NFS3_GAME_EXE_MISSING,
        Err(_) => return NFS3_GAME_IO_ERROR,
    };
    match fs::symlink_metadata(&exe) {
        Ok(m) if m.file_type().is_file() => {}
        _ => return NFS3_GAME_EXE_MISSING,
    }
    match sha256_file(&exe) {
        Ok(actual) if actual == expected_sha256 => {}
        Ok(_) => return NFS3_GAME_EXE_HASH,
        Err(_) => return NFS3_GAME_IO_ERROR,
    }

    let fedata = match child_case_insensitive(path, "fedata") {
        Ok(Some(p)) => p,
        Ok(None) => return NFS3_GAME_FEDATA_MISSING,
        Err(_) => return NFS3_GAME_IO_ERROR,
    };
    if !directory_is_real(&fedata) {
        return NFS3_GAME_FEDATA_MISSING;
    }
    let gamedata = match child_case_insensitive(path, "gamedata") {
        Ok(Some(p)) => p,
        Ok(None) => return NFS3_GAME_GAMEDATA_MISSING,
        Err(_) => return NFS3_GAME_IO_ERROR,
    };
    if !directory_is_real(&gamedata) {
        return NFS3_GAME_GAMEDATA_MISSING;
    }
    NFS3_GAME_OK
}

/// Validate an owner-provided game folder against the pinned Modern Patch 1.6.1.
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
    validate_with(path, NFS3_EXE_SHA256)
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
        fs::create_dir(temp.0.join("FEDATA")).unwrap();
        fs::create_dir(temp.0.join("GAMEDATA")).unwrap();
        let bytes = b"synthetic test executable, not a game".to_vec();
        fs::write(temp.0.join("NFS3.EXE"), &bytes).unwrap();
        (temp, bytes)
    }

    fn digest(bytes: &[u8]) -> [u8; 32] {
        let mut hash = Sha256::new();
        hash.update(bytes);
        hash.finish()
    }

    fn decode_hex(s: &str) -> Vec<u8> {
        s.as_bytes().chunks_exact(2).map(|p| {
            let h = (p[0] as char).to_digit(16).unwrap();
            let l = (p[1] as char).to_digit(16).unwrap();
            ((h << 4) | l) as u8
        }).collect()
    }

    #[test]
    fn sha256_known_vectors_and_stream_boundaries() {
        assert_eq!(
            digest(b"").to_vec(),
            decode_hex("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855")
        );
        assert_eq!(
            digest(b"abc").to_vec(),
            decode_hex("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")
        );
        let data = vec![0x5au8; 131_117];
        let mut reader = &data[..];
        assert_eq!(sha256_reader(&mut reader).unwrap(), digest(&data));
    }

    #[test]
    fn accepts_exact_expected_executable_and_case_insensitive_layout() {
        let (temp, bytes) = fixture();
        assert_eq!(validate_with(&temp.0, digest(&bytes)), NFS3_GAME_OK);
    }

    #[test]
    fn rejects_executable_hash_mismatch() {
        let (temp, _) = fixture();
        assert_eq!(validate_with(&temp.0, [0; 32]), NFS3_GAME_EXE_HASH);
    }

    #[test]
    fn rejects_missing_game_data_directories() {
        let (temp, bytes) = fixture();
        fs::remove_dir_all(temp.0.join("FEDATA")).unwrap();
        assert_eq!(validate_with(&temp.0, digest(&bytes)), NFS3_GAME_FEDATA_MISSING);
    }

    #[test]
    fn rejects_missing_executable() {
        let (temp, _) = fixture();
        fs::remove_file(temp.0.join("NFS3.EXE")).unwrap();
        assert_eq!(validate_with(&temp.0, [0; 32]), NFS3_GAME_EXE_MISSING);
    }

    #[cfg(unix)]
    #[test]
    fn rejects_symlink_executable() {
        use std::os::unix::fs::symlink;
        let (temp, bytes) = fixture();
        fs::remove_file(temp.0.join("NFS3.EXE")).unwrap();
        let other = temp.0.join("outside.exe");
        fs::write(&other, bytes).unwrap();
        symlink(other, temp.0.join("NFS3.EXE")).unwrap();
        assert_eq!(validate_with(&temp.0, [0; 32]), NFS3_GAME_EXE_MISSING);
    }

    #[test]
    fn ffi_rejects_null_path() {
        assert_eq!(
            unsafe { rg_nfs3_validate_game_dir(std::ptr::null()) },
            NFS3_GAME_BAD_PATH
        );
    }
}
