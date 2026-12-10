# God of War Collection — independent integration (0.3.0-alpha)

## Verified upstream facts (2026-12-10)
- [README](https://github.com/luisxl15/GOD-OF-WAR-HD-COLLECTION-ANDROID-PORT/blob/main/README.md): PS Vita ARM code statically recompiled to C, vitart compatibility runtime, GXM-to-Vulkan graphics; demo, no warranty. God of War I and II. US edition PCSA00126; own PKG and account license required by upstream; generated game modules are not in the source repository. Optional HD textures add approximately 1.7 GB on disk. Follow the official upstream installation and license requirements; do not share license files.
- [Android build configuration](https://github.com/luisxl15/GOD-OF-WAR-HD-COLLECTION-ANDROID-PORT/blob/main/android/app/build.gradle.kts): package `com.luisxl.gowcollection`, ARM64, minimum API 28, compile SDK 36. [Manifest](https://github.com/luisxl15/GOD-OF-WAR-HD-COLLECTION-ANDROID-PORT/blob/main/android/app/src/main/AndroidManifest.xml): requires Vulkan 1.1; game runs in `:jogo` process. Upstream includes network permissions for updates/driver downloads; ReGenesis does not control or guarantee the upstream app's offline behavior.
- [Game options](https://github.com/luisxl15/GOD-OF-WAR-HD-COLLECTION-ANDROID-PORT/blob/main/games/gow/game_options.cpp): integer resolution 1–4, FPS 30/60/max, VSync, HD textures. Timing safeguards for QTE/climbing; do not override these or force 60 FPS globally. [Options file location](https://github.com/luisxl15/GOD-OF-WAR-HD-COLLECTION-ANDROID-PORT/blob/main/android/app/src/main/java/com/luisxl/gowcollection/Opcoes.java): `<game folder>/data/vitart_options.ini`.
- [Renderer](https://github.com/luisxl15/GOD-OF-WAR-HD-COLLECTION-ANDROID-PORT/blob/main/runtime/vitart/gxm_vk.cpp) already contains pipeline caching, GPU timestamps, FIFO presentation workarounds and integer render-scale support. [GameActivity](https://github.com/luisxl15/GOD-OF-WAR-HD-COLLECTION-ANDROID-PORT/blob/main/android/app/src/main/java/com/luisxl/gowcollection/GameActivity.java) includes HD texture budget heuristics. Avoid duplicating these systems.
- GitHub metadata returned `license: null`; no main license file in the tree examined (tree SHA 1d243df75d9a406f18f63d7c7115c6d98190de7a). Public visibility does not grant redistribution rights. This project contains no upstream source, modules, APK, drivers, license data, or assets. Obtain permission or a suitable license before redistributing modified upstream code. Linking to its official site and launching a separately installed app are the chosen integration boundaries.

## Working host implementation; Android build not yet verified

A new Android menu opens the installed upstream app via its package's launcher intent, only when the ReGenesis emulation worker is stopped. No game engine is embedded. The Android menu can also export a new 1x preset from a user-selected copy of the upstream options file, using original C++ code over JNI and Storage Access Framework. Apply manually, with the upstream game closed and a backup. No cross-app data writes or automatic changes. The external launcher and exporter are not Android-tested. If the game cannot access its required data or graphics APIs, ReGenesis cannot remedy that by launching it.

| Setting | Low (default for 4 GB) | Balanced (after testing) | Enhanced (after testing) |
|---|---|---|---|
| resolution | 1 | 2 | 2 |
| fps | 30 | 30 | 60 |
| vsync | 1 | 1 | 1 |
| hd_textures | 0 | 0 | 1 |

The original models, maps, audio, saves, combat and QTE options are untouched by the preset editor. HD texture availability is not removed; it is an opt-in quality option. These are recommendations using existing upstream settings, not new GPU optimizations. A 1x render target uses one quarter of the pixels of 2x (all else equal); this does not imply 4x FPS or a particular RAM saving.

## Local preset compiler (Linux/WSL/macOS)

```
bash scripts/test-host.sh
build/host/rg-gow-profile low /path/to/vitart_options.ini /path/to/vitart_options-low.ini
```

Use `balanced` or `enhanced` instead of `low` if desired. Output must be new, not the input or an existing file; the CLI uses exclusive create. Inspect the result, back up the original, then manually apply it to the correct upstream game folder. No game assets or DRM processing occurs. The C++ parser edits only exact upstream key names, collapses duplicate targeted keys, preserves unrelated lines, rejects NUL-containing/over-1 MiB input, and is idempotent. Use the upstream settings menu instead if the file format changes. Android exporter uses the platform's document provider (explicitly choose a new destination). Do not select an alias of the original file.

## Actual engine optimization work remaining (requires rights and local game modules)

1. Pin an authorized revision. Build an untouched baseline using upstream NDK/JDK/Gradle instructions; test its own generated game modules with a lawful copy. Preserve its license checks. Collect 15-minute warm and 60-minute soak baseline.
2. Profile GPU timestamps and presentation times separately from CPU frame time. Keep existing FIFO/Mali workarounds, don't force driver replacement. Use system driver first, test supported alternate driver only when needed and permitted.
3. Evaluate pipeline cache serialization with validated device/driver compatibility, maximum disk budget, and atomic replacement. Profile shader creation stalls before changing the cache. Keep cache I/O off frame-critical paths where safe.
4. Audit texture and staging allocations. Track actual committed bytes and in-flight ownership. Evict only GPU-completed, unreferenced entries; use fences for safety. Consider budget-aware optional texture pack and reuse staging allocations. Do not truncate original textures or change gameplay.
5. Evaluate render-scale selection at safe boundaries using the existing integer 1x–4x path. Require sustained GPU-bound measurements and hysteresis; never reduce simulation ticks. 1x is the floor for the documented path, so no arbitrary sub-native scale. Avoid target recreation every frame.
6. Audit offline installation separately from offline play. No additional mandatory updater, analytics, downloads or background services in ReGenesis. Verify airplane-mode play after lawful setup; do not remove upstream authorization checks.
7. Run regression for both games: initial boot, menus, cutscenes, combat, QTE, puzzles, climbing, bosses, progression, save/reload, audio, controller and touch, trophies. Compare gameplay timing to baseline. Don't ship if features regress. Target sustained 30 FPS when upstream mode supports it; not guaranteed on any RAM size.

## Device validation

Run `bash scripts/gow-device-snapshot.sh` while the game is active. It records device/OS/ABI, memory and thermal data locally; inspect before sharing. It is NOT a frame timing tool. Collect presentation intervals with Perfetto FrameTimeline where supported and upstream GPU timings separately, at the same scene and settings. Record p50/p95/p99 frame intervals, jank, PSS including game process, memory growth, thermal state and battery drain. Initial engineering targets for a 30 FPS path: median ~33.3 ms, p95 <= 40 ms and p99 <= 66.7 ms, no sustained slowdown, no OOM or visible regression. These are acceptance goals, not measurements. Test both Mali and Adreno 4 GB devices. A real game benchmark is mandatory before any speed claims.
