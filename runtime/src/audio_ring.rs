//! Fixed-capacity, allocation-free SPSC stereo PCM ring for Android audio output.
//! One game/mixer producer calls write; the AAudio callback is the sole reader.
use std::cell::UnsafeCell;
use std::sync::atomic::{AtomicU32, AtomicU64, Ordering};

const CAP_FRAMES: u32 = 16_384;
const MASK: u32 = CAP_FRAMES - 1;

struct Ring {
    samples: UnsafeCell<[i16; (CAP_FRAMES as usize) * 2]>,
    head: AtomicU32,
    tail: AtomicU32,
    dropped: AtomicU64,
    underruns: AtomicU64,
}
unsafe impl Sync for Ring {}

static RING: Ring = Ring {
    samples: UnsafeCell::new([0; (CAP_FRAMES as usize) * 2]),
    head: AtomicU32::new(0),
    tail: AtomicU32::new(0),
    dropped: AtomicU64::new(0),
    underruns: AtomicU64::new(0),
};

/// Reset only while the stream is stopped and the producer is quiescent.
#[no_mangle]
pub extern "C" fn rg_audio_ring_reset() {
    RING.head.store(0, Ordering::Relaxed);
    RING.tail.store(0, Ordering::Relaxed);
    RING.dropped.store(0, Ordering::Relaxed);
    RING.underruns.store(0, Ordering::Relaxed);
}

/// Copy as many stereo frames as fit. Overflow drops newest frames, never blocks.
#[no_mangle]
pub unsafe extern "C" fn rg_audio_ring_write(pcm: *const i16, frames: u32) -> u32 {
    if pcm.is_null() || frames == 0 { return 0; }
    let head = RING.head.load(Ordering::Relaxed);
    let tail = RING.tail.load(Ordering::Acquire);
    let used = head.wrapping_sub(tail).min(CAP_FRAMES);
    let count = frames.min(CAP_FRAMES - used);
    let dst = (*RING.samples.get()).as_mut_ptr();
    for i in 0..count {
        let slot = ((head.wrapping_add(i) & MASK) as usize) * 2;
        let src = pcm.add((i as usize) * 2);
        dst.add(slot).write(src.read());
        dst.add(slot + 1).write(src.add(1).read());
    }
    RING.dropped.fetch_add((frames - count) as u64, Ordering::Relaxed);
    RING.head.store(head.wrapping_add(count), Ordering::Release);
    count
}

/// Fill the complete output buffer; unavailable frames become silence.
/// Returns the number of real frames consumed by this callback.
#[no_mangle]
pub unsafe extern "C" fn rg_audio_ring_read(out: *mut i16, frames: u32) -> u32 {
    if out.is_null() || frames == 0 { return 0; }
    let tail = RING.tail.load(Ordering::Relaxed);
    let head = RING.head.load(Ordering::Acquire);
    let available = head.wrapping_sub(tail).min(CAP_FRAMES);
    let count = frames.min(available);
    let src = (*RING.samples.get()).as_ptr();
    for i in 0..count {
        let slot = ((tail.wrapping_add(i) & MASK) as usize) * 2;
        let dst = out.add((i as usize) * 2);
        dst.write(src.add(slot).read());
        dst.add(1).write(src.add(slot + 1).read());
    }
    for i in count..frames {
        let dst = out.add((i as usize) * 2);
        dst.write(0);
        dst.add(1).write(0);
    }
    RING.underruns.fetch_add((frames - count) as u64, Ordering::Relaxed);
    RING.tail.store(tail.wrapping_add(count), Ordering::Release);
    count
}

#[no_mangle]
pub extern "C" fn rg_audio_ring_queued() -> u32 {
    let head = RING.head.load(Ordering::Acquire);
    let tail = RING.tail.load(Ordering::Acquire);
    head.wrapping_sub(tail).min(CAP_FRAMES)
}

#[no_mangle]
pub unsafe extern "C" fn rg_audio_ring_stats(dropped: *mut u64, underruns: *mut u64) {
    if !dropped.is_null() { dropped.write(RING.dropped.load(Ordering::Relaxed)); }
    if !underruns.is_null() { underruns.write(RING.underruns.load(Ordering::Relaxed)); }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn bounded_wraparound_overflow_and_silence() {
        rg_audio_ring_reset();
        let source: Vec<i16> = (0..((CAP_FRAMES as usize + 32) * 2))
            .map(|x| (x as i16).wrapping_mul(3)).collect();
        let written = unsafe { rg_audio_ring_write(source.as_ptr(), CAP_FRAMES + 32) };
        assert_eq!(written, CAP_FRAMES);
        assert_eq!(rg_audio_ring_queued(), CAP_FRAMES);
        let mut first = vec![0i16; 16 * 2];
        assert_eq!(unsafe { rg_audio_ring_read(first.as_mut_ptr(), 16) }, 16);
        assert_eq!(&first[..], &source[..32]);
        let extra: Vec<i16> = (0..(32 * 2)).map(|x| (9000 + x) as i16).collect();
        assert_eq!(unsafe { rg_audio_ring_write(extra.as_ptr(), 32) }, 16);
        assert_eq!(rg_audio_ring_queued(), CAP_FRAMES);
        let mut all = vec![1i16; (CAP_FRAMES as usize + 8) * 2];
        assert_eq!(unsafe { rg_audio_ring_read(all.as_mut_ptr(), CAP_FRAMES + 8) }, CAP_FRAMES);
        assert!(all[(CAP_FRAMES as usize * 2)..].iter().all(|&x| x == 0));
        assert_eq!(rg_audio_ring_queued(), 0);
        let mut dropped = 0; let mut underruns = 0;
        unsafe { rg_audio_ring_stats(&mut dropped, &mut underruns); }
        assert_eq!(dropped, 48);
        assert_eq!(underruns, 8);

        // Concurrent SPSC stress: the producer may wrap the ring many times while
        // the consumer verifies every frame in order. This is deliberately one
        // test because the FFI ring is a process-wide singleton.
        rg_audio_ring_reset();
        const N: u32 = 250_000;
        let mut source = vec![0i16; (N as usize) * 2];
        for i in 0..N as usize {
            let left = (i as i16).wrapping_mul(7);
            source[i * 2] = left;
            source[i * 2 + 1] = !left;
        }
        std::thread::scope(|scope| {
            let producer_source = &source;
            let producer = scope.spawn(move || {
                let mut sent = 0u32;
                while sent < N {
                    let queued = rg_audio_ring_queued();
                    let free = CAP_FRAMES - queued;
                    if free == 0 { std::thread::yield_now(); continue; }
                    // Do not intentionally submit more frames than available capacity:
                    // this stress test verifies lossless SPSC ordering, not overflow policy.
                    let n = free.min(128).min(N - sent);
                    let written = unsafe {
                        rg_audio_ring_write(producer_source.as_ptr().add(sent as usize * 2), n)
                    };
                    sent += written;
                    if written == 0 { std::thread::yield_now(); }
                }
            });
            let consumer = scope.spawn(|| {
                let mut received = 0u32;
                let mut output = vec![0i16; 256 * 2];
                while received < N {
                    let available = rg_audio_ring_queued();
                    if available == 0 { std::thread::yield_now(); continue; }
                    let count = available.min(256).min(N - received);
                    let got = unsafe { rg_audio_ring_read(output.as_mut_ptr(), count) };
                    assert_eq!(got, count);
                    for i in 0..count as usize {
                        let left = ((received as usize + i) as i16).wrapping_mul(7);
                        assert_eq!(output[i * 2], left);
                        assert_eq!(output[i * 2 + 1], !left);
                    }
                    received += count;
                }
            });
            producer.join().unwrap();
            consumer.join().unwrap();
        });
        assert_eq!(rg_audio_ring_queued(), 0);
        let mut dropped = 1; let mut underruns = 1;
        unsafe { rg_audio_ring_stats(&mut dropped, &mut underruns); }
        assert_eq!(dropped, 0);
        assert_eq!(underruns, 0);
    }
}
