# v0.7 validation — 2026-12-10

## Actual results
- C++ Release: 9/9 CTest tests pass.
- C++ Debug AddressSanitizer/UndefinedBehaviorSanitizer: 9/9 pass.
- Python memory profiler: 5/5; APK verifier: 14/14.
- Java standalone playback suite: pass (includes 3600 simulated frames).
- All shell scripts parse under `bash -n`; workflow parses as YAML (not a GitHub Actions execution).
- Build preflight failed with exit 1: Cargo/rustup/Gradle/Android SDK not available. Download host `dl.google.com` could not resolve in terminal. No APK generated.

## New save regression
Mock mGBA simulates 128 KiB autodetect capacity and 8 KiB final cartridge size. Cases cover padding with erased bytes, reopen after size detection, reopen before a frame, safe shrink of an erased tail, refusing to discard non-erased bytes both at restore and after a frame, and rejecting nonstandard size. Other core strict-size behavior retained. This is not a validation against all real cartridges or mGBA itself. GBA save compatibility only; RTC and other special cartridge peripherals are not implemented.

## Upstream review
Pinned candidate: [mGBA 0.10.5](https://github.com/mgba-emu/mgba/commit/26b7884bc25a5933960f3cdcd98bac1ae14d42e2). Inspected upstream CMake target, [libretro implementation](https://github.com/mgba-emu/mgba/blob/26b7884bc25a5933960f3cdcd98bac1ae14d42e2/src/platform/libretro/libretro.c), and MPL 2.0 license text through GitHub. The upstream save-size callback can return 128 KiB before autodetection. The pinned revision is a reproducible candidate, not a claim that it is latest or free of vulnerabilities. Complete upstream source and notices must be reviewed before public redistribution. The source bundle here does not include third-party core code or commercial game assets.

## Remaining release gates
Execute GitHub Actions in an authorized repository; verify APK and install on ARM64 device; test actual GBA ROM with legally obtained homebrew or user-owned content; measure audio/video, save/restore, offline and thermal behavior. NFS, God Hand and God of War engine integration and benchmark remain uncompleted. No demonstrated FPS or RAM improvements for those games. No repository published.
