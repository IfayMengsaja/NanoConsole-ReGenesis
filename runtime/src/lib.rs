//! Bounded CPU-side asset cache. Not a replacement for a game's own allocator.
use std::collections::{HashMap, VecDeque};

pub struct AssetCache {
    capacity: usize,
    used: usize,
    entries: HashMap<u64, Box<[u8]>>,
    order: VecDeque<u64>,
    max_entries: usize,
}
impl AssetCache {
    pub fn new(capacity: usize, max_entries: usize) -> Self {
        Self { capacity, used: 0, entries: HashMap::new(), order: VecDeque::new(), max_entries }
    }
    pub fn used(&self) -> usize { self.used }
    fn remove(&mut self, key: u64) {
        if let Some(value) = self.entries.remove(&key) { self.used -= value.len(); }
        self.order.retain(|&k| k != key);
    }
    fn evict_one(&mut self) -> bool {
        if let Some(key) = self.order.pop_front() {
            if let Some(value) = self.entries.remove(&key) { self.used -= value.len(); }
            true
        } else { false }
    }
    pub fn set_capacity(&mut self, capacity: usize) {
        self.capacity = capacity;
        while self.used > capacity { if !self.evict_one() { break; } }
    }
    pub fn insert(&mut self, key: u64, data: Box<[u8]>) -> Result<(), Box<[u8]>> {
        let size = data.len();
        if size > self.capacity || self.max_entries == 0 { return Err(data); }
        self.remove(key);
        while self.used > self.capacity - size || self.entries.len() >= self.max_entries {
            if !self.evict_one() { return Err(data); }
        }
        self.used += size;
        self.entries.insert(key, data);
        self.order.push_back(key);
        Ok(())
    }
    pub fn get(&mut self, key: u64) -> Option<&[u8]> {
        if self.entries.contains_key(&key) {
            self.order.retain(|&k| k != key);
            self.order.push_back(key);
        }
        self.entries.get(&key).map(|v| v.as_ref())
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test] fn evicts_least_recently_used() {
        let mut c = AssetCache::new(8, 3);
        c.insert(1, vec![0;4].into_boxed_slice()).unwrap();
        c.insert(2, vec![0;4].into_boxed_slice()).unwrap();
        assert!(c.get(1).is_some());
        c.insert(3, vec![0;4].into_boxed_slice()).unwrap();
        assert!(c.get(2).is_none()); assert_eq!(c.used(), 8);
        c.set_capacity(0); assert_eq!(c.used(), 0);
    }
    #[test] fn oversize_does_not_replace_existing() {
        let mut c = AssetCache::new(4, 2);
        c.insert(1, vec![0;4].into_boxed_slice()).unwrap();
        assert!(c.insert(1, vec![0;5].into_boxed_slice()).is_err());
        assert_eq!(c.get(1).unwrap().len(), 4);
    }
    #[test] fn entry_count_is_bounded() {
        let mut c = AssetCache::new(4, 1);
        c.insert(1, Box::new([])).unwrap(); c.insert(2, Box::new([])).unwrap();
        assert!(c.get(1).is_none());
    }
}

/// Conservative frontend cache allowance, not a process-wide RAM limit.
#[no_mangle]
pub extern "C" fn rg_cache_budget_mib(available_mib: u64, low_memory: u32) -> u32 {
    if low_memory != 0 { return 8; }
    (available_mib / 32).clamp(8, 64) as u32
}
#[cfg(test)]
mod budget_tests {
    use super::*;
    #[test] fn budget_bounded() {
        assert_eq!(rg_cache_budget_mib(0,0),8);
        assert_eq!(rg_cache_budget_mib(1024,0),32);
        assert_eq!(rg_cache_budget_mib(u64::MAX,0),64);
        assert_eq!(rg_cache_budget_mib(4096,1),8);
    }
}

mod render_queue;
mod pcm_write;

mod input;
mod audio_ring;

mod game_folder;

pub mod asset_pack;

mod asset_reader;
pub mod vfs;
