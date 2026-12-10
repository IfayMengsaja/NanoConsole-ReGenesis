# v0.8 — Real-core integration gate

## Actual local results
- Compiled original ARM7TDMI assembly using Clang 17 and LLD; ELF machine ARM, entry point 0x08000000. Extracted 512 KiB GBA fixture (mostly zero padding), verified branch instruction and minimal header/checksum. This is a build/format check, not execution in an emulator. The Nintendo logo is intentionally not included; the test assumes mGBA HLE/skip BIOS, not original hardware.
- New real-core harness compiled in Release and sanitizer builds. It is not counted as a passing test until executed against real mGBA.
- Release CTest: 9/9 pass. ASan + UBSan CTest: 9/9 pass. Python: 5 profiler + 14 verifier tests pass. Java playback suite passes.
- Real mGBA test attempted, stopped at Git clone: DNS resolution of github.com failed (exit 128).
- Android build attempted, preflight failed (exit 1): Cargo, rustup, Gradle and SDK unavailable. No APK produced. Rust tests not run. No CI run or GitHub repository published.

## New mandatory CI gate (not yet executed)
`test-real-mgba.sh` requires the pinned clean mGBA checkout, compiles the real host Libretro core and runs the original GBA probe through the existing C++ Session. It checks 720 emulated frames in four phases (released, held A, released, reopen), geometry, all framebuffer pixels, PCM callback delivery and save/close/reopen. The probe is silent; this does not prove audible output or cartridge battery-save behavior (separate mock tests remain). The script exits nonzero on any failure and does not substitute mock results. The Android build must still verify ABI, alignment, signature, and actual device behavior. The source package contains no commercial game assets.

## Product status
NFS and God of War external launcher entries are unchanged. God Hand and NFS Unlimited engine integrations remain unimplemented. No engine-level optimization or game FPS improvement is demonstrated in this version. Target 4 GB and original gameplay are requirements, not measured achievements. See actual logs under test-logs/.
