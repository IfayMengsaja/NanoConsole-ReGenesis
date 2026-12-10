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

## Milestone 2: GLES3 draw component
The new component consumes the pinned GfxVertex and GfxState contracts, preserving screen-space perspective, ARGB diffuse/specular, texture operations, alpha comparison, fog, blending, depth and the upstream additive headlight offset/no-depth-write rule. It uses one reusable VBO/VAO with a maximum 8 MiB vertex buffer and never silently truncates a draw. Texture ownership, filtering, render targets, frame locks, thread queue, EGL window lifecycle, audio and actual game integration remain pending. This is not a full implementation of gfx.h. CI executes a synthetic pixel probe via Mesa software EGL on Linux and cross-compiles the same probe for Android ARM64. No game assets are involved. On a compatible Android device, use adb to push and run gles-android in a fresh /data/local/tmp path. Some devices may not permit EGL from shell; that is not proof of app-level incompatibility. No GPU performance or gameplay claim follows from pixel-probe success. Upstream MIT license accompanies the artifact.

## Milestone 3: texture ownership and budget
Linux GLES3 pixel validation passed in probe #4; Android linking failed because the NDK requires GLESv3 for core ES3 functions. The compiler now uses GLESv2 on Mesa/Linux and GLESv3 on Android. The new texture manager allocates explicit RGBA8 mip chains with a caller-supplied budget (64 MiB is a proposed starting point, not a measured requirement). It validates dimensions, upload lengths and mip completeness, caches sampler state, and releases accounted bytes on deletion. Row staging is bounded to 8 KiB; row-by-row upload prioritizes bounded RAM and must be profiled for driver overhead. No automatic eviction, downsampling or texture deletion occurs on budget exhaustion; allocation fails explicitly for the future caller to handle. Budget counts nominal texture storage, not driver allocations, metadata or process RAM. The upstream automatic-mip flag selects filtering; all levels must still be supplied by the driver. Synthetic Mesa tests check ARGB, mip completeness, budget rejection and reclamation. Real GLES devices, renderer integration, texture fidelity across game assets and sustained 4 GB performance remain untested.
