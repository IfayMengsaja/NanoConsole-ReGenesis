# NFS III Android port: milestone 1 (experimental)
Upstream: https://github.com/Buyukcaglar/NFS3/tree/d6216f7537b73c4f757730504f47842c2e1920f3 (MIT for upstream source). Upstream supports Windows, PS3, and Vita, not Android. Its generated lifted game code and original disc data must be obtained/generated privately by the owner; never upload them or the game executable to this public repository.

This milestone implements the upstream plat.h contract for Android/POSIX: zero-initialized arena, monotonic/virtual clock, directory/file metadata, detached guest and worker threads, semaphores. The optional spinning helper remains off until measured; no CPU affinity or unsafe fast-math. The existing upstream x87 rounding test is built unchanged against the upstream implementation on Linux and Android. Neither component includes the actual game. The original Android renderer, audio, input, runtime integration, private game generation and full gameplay are not yet implemented.

CI NFS III native Android port probes is separate from the primary APK workflow. It runs host tests and cross-compiles ARM64/API 26 executables. Successful cross-compilation is not Android execution. The upstream x87 test may expose arithmetic discrepancies, which must not be suppressed.

On a physical ARM64 Android device with authorized ADB, extract the artifact in a local directory, verify SHA256SUMS, and run:
```sh
adb push x87-android /data/local/tmp/rg-x87-probe
adb push platform-android /data/local/tmp/rg-platform-probe
adb shell chmod 700 /data/local/tmp/rg-x87-probe /data/local/tmp/rg-platform-probe
adb shell /data/local/tmp/rg-x87-probe
adb shell /data/local/tmp/rg-platform-probe /data/local/tmp
adb shell rm /data/local/tmp/rg-x87-probe /data/local/tmp/rg-platform-probe
```
Use a fresh device/test path if these names already exist. No user saves or game assets required. The semaphore interface has no destructor; test process exit reclaims it. Guest runtime process-lifetime ownership must be reviewed before integrating. Timing measurements in these probes are functional checks, not game FPS or RAM benchmarks.

Next port milestones: verify Android numerical test; implement isolated Android lifecycle and native window; adapt GLES renderer with original fog, lighting and HUD; implement input and audio; local owner-provided game generation; run feature parity and sustained profiling on 4 GB Mali/Adreno devices. Preserve x87 rounding, deterministic timing, race/traffic/police AI and original content; never change gameplay solely to improve benchmark numbers.
