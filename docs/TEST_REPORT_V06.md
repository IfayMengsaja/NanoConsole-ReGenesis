# ReGenesis v0.6 alpha — validation, 2026-12-10

## Scope and results

| Check | Result |
|---|---|
| Native C++ Release CTest | 8/8 passed |
| Native Clang AddressSanitizer + UBSan CTest | 8/8 passed |
| Python memory profiler | 5/5 passed |
| Python APK verifier | 12/12 passed (synthetic ZIP/ELF fixtures) |
| Java 17 playback suite | passed: fractional FPS over 3600 frames, large stall, reset, partial PCM writes, no-progress timeout, cancellation and invalid writes |
| Real Clang/LLD AArch64 ELF | passed 16 KiB PT_LOAD validation; freestanding test function only, no Android APIs or SDK |
| Rust tests | NOT RUN: no cargo/rustup |
| Android compiler | BLOCKED: missing SDK/NDK and Gradle |
| Android installation / game benchmarks | NOT RUN |

See `test-logs/*v06.txt`. The tests prove component-level behavior, not game performance. The Android Java Activity and JNI changes have not been compiled against the actual Android SDK. No APK is included.

## New playback behavior

The clock reanchors after substantial stalls instead of scheduling a long burst of overdue emulated frames. It does not skip frames, change core FPS, or change game logic. AudioTrack nonblocking PCM writes are retried in small waits, with a no-progress timeout of 250 ms. A pause/stop cancels pending audio; a sustained sink failure is reported rather than hidden. This is not a guarantee of low latency or smooth audio: the worker still handles rendering, saving and audio sequentially, and device-specific scheduling and drivers can still cause stalls.

The new Java components are standard-library-only and tested on JDK. Source references: https://developer.android.com/reference/android/media/AudioTrack and https://developer.android.com/tools/sdkmanager. The memory budget remains a recommendation, not a process hard limit. The new code affects ReGenesis Libretro diagnostic/optional core, not the engine of an external app.

## Release blockers

No working network from build terminal to clone upstream; no Android SDK, NDK, Gradle or Rust compiler. No physical Android device or original game files. God of War and NFS remain external launcher entries; God Hand and NFS Unlimited are not integrated. No publication to GitHub. Stable release requires Android build, physical tests, game-specific integration, feature-parity and license verification. Do not advertise this as a finished console.
