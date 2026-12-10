# 4 GiB design envelope — v0.4 alpha

4 GB is the target device class, not memory available to the game. Android-visible total RAM varies. PSS is a process accounting metric, not a full GPU memory measurement. No guaranteed 30/60 FPS or 4 GB device compatibility is claimed.

## Implemented
- `frame_copy`: canonical ARGB to native RGBA8888 with row-stride checks; JNI now locks the software Bitmap directly, removing the Java int[] frame staging allocation. It is not zero-copy and is not a Vulkan optimization. At 240x160 this eliminates 150 KiB of pixel array payload; at 1280x720 about 3.52 MiB. Actual CPU and RAM differences require device measurements.
- `FrameWindow`: 501 fixed counters, 0.5 ms buckets; p50/p95/p99 estimated upper bucket edges, last bucket means >=250 ms (reported 250.5 ms). No allocation per sample. Measures Canvas submission intervals, not display present times nor GPU timings. Windows reset when paused. PSS sampling on the emulation thread is itself a possible perturbation; no GPU timing claimed.
- `QualityGate`: advisory only. 30/60 FPS, 5 seconds minimum samples; lower/investigate on low memory, thermal severe, available memory below max(512 MiB, 20% of visible total), or process PSS above min(850 MiB, 25% of visible total). Two slow windows trigger advice; three clean windows with additional headroom permit a higher-quality trial. Thresholds are provisional engineering policy, not Android guarantees. Unknown thermal status is insufficient evidence. A promotion is never proof of long-run stability. No game logic, physics, AI, content, or audio is changed by this policy.
- `rg-quality` consumes manually prepared CSV summaries (not a collector for an external app). Each row must be a nonoverlapping measured window, same device, game, scene and preset; reset between presets. 10-second windows recommended. Never use host diagnostic measurements to certify GoW/NFS.
- God of War export offers 1x/30 and 2x/30 with original textures and VSync. Port remains external; user must apply settings manually after backup. HD textures remain available upstream. No upstream source or game data included. Vulkan 1.1 and compatible ARM64 GPU/driver required upstream.
- APK staged until signature, alignment and ABI checks succeed. Previously verified APK may remain in dist on failure; check exit code, not merely file existence.

## Quality ladder for a 4 GB device
1. Use 1x/30, VSync on, original textures. Test original timing and all content.
2. Trial 2x/30 only with clean measurements. Compare same demanding scenes; 2x costs 4x pixel count, not necessarily 4x total GPU time.
3. Test 60 FPS only if supported by original/upstream timing and sustained measurements. Do not use uncapped FPS as a fix. HD texture option is independent and not recommended as the default for 4 GB.
4. If 1x fails, diagnose CPU, GPU, storage or driver separately. Do not remove enemies, traffic, cutscenes or mission content. Do not silently force frameskip or change physics.

## Real-device acceptance gates (not run)
- Physical ARM64 4 GB Adreno and Mali phones; record OS, SoC, driver, available RAM, package revision and content hash. Record 60-minute sessions per preset, cold/warm cache runs, airplane mode after lawful installation.
- Collect actual presentation intervals (Perfetto/FrameTimeline when supported), CPU/GPU timing, process PSS, GPU allocation where available, thermal status, audio underruns, input latency. For 30 FPS provisional p95 <=40 ms and p99 <=66.7 ms; repeat under heat. PSS target <=850 MiB and free headroom >=512 MiB/20% visible total, whichever is larger. No LMK, crashes, save loss or gameplay divergence. Targets not measured here.
- God of War: both campaigns, QTE, climbing, bosses, cutscenes, trophies, saves and restart. NFS: career, free roam, pursuit, traffic, customization and save. God Hand: combat, enemy AI, movesets, camera, cutscenes and save. All remain unverified.
- First measure cold shader compilation vs warm cache. Use GPU timestamps and texture residency evidence before changing renderer. Reuse upstream pipeline cache and Mali-specific path; don't add duplicate caches. ASTC/ETC2 only with supported format and renderer validation; lossless original data kept. GPU optimization must happen in each authorized native port, not a separate launcher.

## Run
```
bash scripts/test-host.sh
build/host/rg-quality examples/quality-synthetic.csv
bash scripts/build-apk.sh
```
CSV example is synthetic, not benchmark data. Output is a recommendation, never an automatic override.

## References
- https://developer.android.com/games/optimize/adpf/best-practices-adpf
- https://developer.android.com/games/optimize/vitals/slow-session
- https://developer.android.com/games/optimize/textures
- https://developer.android.com/games/develop/vulkan/frame-pacing-extensions
- https://developer.android.com/reference/android/app/ActivityManager.MemoryInfo
- https://developer.android.com/ndk/reference/group/bitmap
- https://github.com/luisxl15/GOD-OF-WAR-HD-COLLECTION-ANDROID-PORT
