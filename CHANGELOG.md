# Unreleased

- Game screens: glass bezel with a halo in the game colour, title and memory chips, boot overlay, glass pad buttons, large Fire button, cross D-pad for GBA, a DOOM start screen with cover. Chips, tag and dock now draw as one glass surface instead of stacked shapes. Seen on the MEmu emulator only; GBA path ran a free MIT test ROM (graphics only).
- Liquid-glass launcher: ten new covers, ambient glow from the focused cover, brand splash, Chakra Petch titles, ports entry in the dock, smaller pad. Captured on the MEmu emulator (all three themes, List layout); not yet seen on a phone.
- Launcher rebuilt as a console-style carousel with theme and layout choice, English UI, art from the generated set, landscape game view with side pads, and short motion (staggered intro, focus scale, press pulse, screen crossfade). Checked on an Android 9 emulator only.
- Packed directory VFS (`runtime/src/vfs.rs`): manifest maps logical paths to lossless RGPK files, ASCII case-insensitive lookup, rejects traversal, duplicates and length mismatches. C ABI `rg_vfs_*`, CLI `rg-pack pack-dir` / `verify-dir`. Not yet wired into the NFS III stdio bridge; no device or game measurements.

# v0.8.0-alpha

- Original GBA color/input probe and reproducible Clang build script.
- Mandatory CI smoke gate against pinned actual mGBA, with 720-frame host harness.
- Build/test logs explicitly distinguish local pass from blocked external execution.

# v0.6.0-alpha

- Add bounded-wait PCM drain and monotonic playback clock; JDK-only regression tests.
- Add audio underrun and pacing stall telemetry; avoid per-frame closure creation.
- Harden APK ELF/ZIP verification (12 Python test cases); verify a real cross-compiled AArch64 ELF fixture.
- Add toolchain diagnostics and interactive SDK package setup.
- Host C++ 8/8 Release and sanitizer, Python 5+12 tests and Java playback suite passed. Android and Rust untested.

# v0.5.0-alpha

- Prevent saving on failed core initialization and preserve incompatible save files.
- Read-only file-backed ROM mapping for cores requiring in-memory content, with lifetime through deinit.
- Restrict to one active core per process; use synced temporary saves and skip unchanged writes.
- Add verified external NFS package launcher entries and multi-process ADB PSS profiler.
- 8 native Release and sanitizer cases; 5 Python parser tests passed on host. Android/Rust builds and game tests pending.

## 0.4.0-alpha
- Native RGBA bitmap path and host tests.
- Fixed-memory frame histogram and 4 GB quality advice with CLI.
- God of War 1x/2x manual export.
- APK verification before publication.
- Host 8/8 Release and sanitizer; Android/Rust blocked.

# Changelog

## 0.3.0-alpha
- Added independent launch entry for installed God of War Collection Android port.
- Added original C++ graphics preset transformer, local CLI and Android JNI/SAF export of low preset.
- Added exclusive-create CLI test, preset parser tests, and upstream-specific diagnostic capture script.
- Updated port matrix, licensing policy and build/validation documentation.
- Host Release and sanitizer tests pass (5/5 each); Android and actual game not tested. No upstream code or assets included.

## 0.2.0-alpha
- Initial Android frontend, native session and synthetic diagnostic core, Rust cache, build pipeline and host tests.

## v0.7.0-alpha — GBA build candidate and save compatibility
- Pin mGBA 0.10.5 commit `26b7884bc25a5933960f3cdcd98bac1ae14d42e2` for CI, with a required-core APK verification flag.
- Add a single-command build recipe with optional local source checkout and upstream source/notice archive.
- Handle conservative mGBA GBA cartridge save size autodetection; refuse truncation of non-erased tails, including shrinkage after a frame.
- Host release and ASan/UBSan: 9/9; Python: 19/19; Java playback: pass. No actual mGBA core, Rust, Android APK, or physical game test completed.
