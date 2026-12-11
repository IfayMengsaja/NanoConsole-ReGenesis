# Low-RAM ports: research and implementation (2026-12-11)

## Status
- The Last of Us (2013 PS3) is now the primary catalog option via separately installed ARMSX3; Remastered remains an alternate. ARMSX3 source build identifies com.armsx3 and com.armsx3.play. Android 1.8.1 release includes API 30/33/35 builds and an ARMv8.1 legacy variant. Not all ARM64 CPUs qualify.
- ARMSX3 1.7 notes report a roughly 1 GB memory reduction in TLOU and freeze fixes; 1.7.4 optimizes four SPU routines; 1.7.6 uses PGO on Odin 3. These are upstream claims, not ReGenesis benchmarks. PS3 emulation still has Cell/SPU/RSX overhead; it is not inherently faster than PS4 AOT.
- Bloodborne Android 2.4.1 is the reviewed native AOT path (commit 307fbf99866d3675dea9099dc9c5ce3f0406ebd1). The upstream memory plan records ~5988 MB PSS in copy mode in Yharnam on AYN Thor, ~7828 MB in an early unified-memory experiment. The game's tiled texture data cannot simply be discarded; it may be required for exact regeneration and readback. Current releases improved sharing for selected buffer classes, but not enough evidence for 4 GB. Mali remains unsupported. Do not change guest address-space size, discard dirty GPU pages, or enable global zero-copy blindly.
- Prepare AOT on a PC with the upstream owner-provided-game workflow, not on a 4 GB device. No licensing bypass, generated proprietary code or game assets are published.

## Implemented: RGPK v1
Rust core (runtime/src/asset_pack.rs) and host CLI (rg-pack). Uses system zlib via C ABI; no added Rust crate dependencies. 256 KiB independent lossless blocks, 16-byte header, 16-byte index entries, CRC32 per uncompressed block, raw fallback when compression expands. Index is on disk, validated for contiguous extents and exact length, max original length 128 GiB. Read-at reuses a 256 KiB decode buffer and 256 KiB encoded buffer; one cached block. This is approximately 512 KiB explicit reader buffer payload, excluding zlib internal workspace, caller output, filesystem page cache and allocator overhead. Pack uses bounded buffers and verifies every decoded byte against original. Output is exclusive-create, removed on reported error; interruption may leave a partial file, which must be verified before use. CRC32 detects accidental corruption, not authenticity. Original source must remain immutable throughout packing/reading. Not a replacement for an engine's filesystem or streaming allocator. Never rename RGPK to a game-native archive or expect games to open it.

Host Linux: install Rust and system zlib development files (zlib1g-dev on Debian/Ubuntu). Run:
    
    cargo test --manifest-path runtime/Cargo.toml --locked
    cargo build --manifest-path runtime/Cargo.toml --release --bin rg-pack
    runtime/target/release/rg-pack pack /private/original.asset /private/derived.rgpack
    runtime/target/release/rg-pack verify /private/derived.rgpack /private/original.asset
    runtime/target/release/rg-pack unpack /private/derived.rgpack /private/restored.asset

Never upload commercial originals, packs, or generated code to CI or public Git. Keep original data unchanged. The pack is for controlled adapter experiments, not an automatic way to shrink existing games; already-compressed inputs can grow by index overhead.

## Next engine work and acceptance
1. Record baseline on physical ARM64 Adreno and Mali phones (2/3/4 GB device classes, visible RAM, OS, driver, thermal state). Capture game plus native descendants, GPU allocations, anonymous RSS/swap, PSS, cold/warm frame times. scripts/profile-memory.py bloodborne or tloups3 collects only recognized package processes, not necessarily native descendants; do not treat it as total memory.
2. Inventory original file formats; measure read patterns and compression ratio on owned assets. Use native container support (CHD for PS1 when validated), then integrate an RGPK read-at adapter only where the original file API permits exact byte reads. Avoid transcoding executable or already-compressed archives without evidence.
3. Keep guest simulation and timing unchanged. Start Bloodborne at low render resolution (360p if supported), 30 FPS cap, original gameplay, no frame generation; measure rather than force. Profile GPU memory separately, texture/RT usage, buffer lifetimes and fences. Prioritize safe reuse, completion-gated eviction of regenerable GPU caches, transient attachments and bounded staging before texture modification.
4. Lossless disk compression does not imply lower resident GPU memory. ASTC/ETC2/Basis texture conversion is usually lossy and requires supported formats, exact color/alpha/normal-map handling, renderer-aware mapping and visual comparisons. Preserve originals; optional derived texture quality only, not a default rewrite. Do not convert PS4 tiled textures generically.
5. Compare 15-min warm and 60-min soak, boot, combat, cutscenes, loading, save/reload, actual presentation p95/p99 and original speed. Measure 4 GB before 3/2 GB. No LMK, no visual or gameplay divergence. Fail closed if memory or graphics requirements cannot be met. No universal FPS promise.

## Sources
- https://github.com/ARMSX2/ARMSX3/releases/tag/1.8.1
- https://github.com/ARMSX2/ARMSX3/releases
- https://github.com/ducvd89/Bloodborne-Android/blob/307fbf99866d3675dea9099dc9c5ce3f0406ebd1/docs/ANDROID_UNIFIED_MEMORY_PLAN.md
- https://github.com/ducvd89/Bloodborne-Android/releases/tag/android-2.4.1
- https://developer.android.com/games/optimize/memory-reduction
- https://developer.android.com/games/optimize/memory-monitoring
- https://developer.android.com/games/optimize/textures
- https://developer.android.com/games/optimize/optimization-tips
- https://registry.khronos.org/KTX/specs/2.0/ktxspec.v2.html
- https://facebook.github.io/zstd/

## Native read adapter
The Rust asset reader now exposes a C ABI for explicit raw/RGPK file selection, 64-bit read-at offsets, file length and close. A process-wide limit of eight open handles caps RGPK explicit decode/encoded buffers at 4 MiB, excluding zlib, caller memory and page cache. Handles are single-thread-owned and files must remain private, immutable and regular. The C probe compares 2048 random reads, cross-block and EOF behavior, checksum rejection and handle exhaustion/reuse. It runs on Linux and is cross-linked for ARM64 with synthetic fixtures. No game filesystem is hooked yet: the ABI is intended for future audited engine integration, not a claim that any commercial game now consumes RGPK. NFS3 linker commands now include zlib and Android cargo builds select only the library.

## Experimental NFS3 file API overlay
The stdio adapter (runtime/asset_stdio.c) uses glibc fopencookie or Android Bionic funopen64 (API 24+, ARM64) to expose an immutable RGPK as FILE*, preserving read/seek/tell/close behavior. It is tested against synthetic raw bytes, EOF, corrupt checksums and explicit selection. The generator ports/nfs3/prepare_asset_kernel.py obtains win_kernel.c from the pinned upstream Git object and writes a new copy outside the upstream checkout, with a read-only OPEN_EXISTING hook and error handling for ReadFile/SetFilePointer/MapViewOfFile. CI compiles this actual upstream-derived translation unit on host and ARM64; it does not link a complete game. Future owner-local full build must include the generated kernel *instead of* original win_kernel.c, link asset_stdio.c plus Rust and zlib, and configure the exact resolved host path RG_NFS3_ASSET_RAW and RG_NFS3_ASSET_PACK before startup. The raw original must remain present, and rg-pack verify must succeed before selection; the runtime compares lengths but not full identity. Unselected paths and write-capable opens remain raw. No silent fallback when selected pack fails. This one-file experiment does not reduce installed size while the original remains present, and cannot be assumed to reduce PSS or GPU RAM. Test real file access patterns before enabling additional assets. Never publish commercial data or packs. Android physical execution and game-level integration remain pending.
