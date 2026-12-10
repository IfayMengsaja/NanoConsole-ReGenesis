# Low-memory asset streaming experiment

See [research and limitations](docs/LOW_RAM_PORTS.md). Rust RGPK lossless seekable asset packs, PS3 The Last of Us external launcher and additional memory-profiling package aliases. No commercial engine uses RGPK yet; no 4 GB gameplay certification.

# v0.8 alpha — real-core integration gate

Original ARM7TDMI GBA test cartridge, mandatory CI real-mGBA host smoke test, and device-test instructions. Local ROM compilation and prior regression tests passed; real-core execution and APK build are blocked. See [v0.8 validation](docs/TEST_REPORT_V08.md).

# v0.7 alpha — pinned GBA build candidate

See [v0.7 validation](docs/TEST_REPORT_V07.md). Build with `bash scripts/build-playable.sh`. The CI candidate now requires mGBA. No APK or real gameplay test has completed. Older sections below are historical.

# v0.6 alpha — playback and APK verification

New: monotonic frame deadline controller, cancellable nonblocking PCM writes with stall detection, audio underrun telemetry, stricter ELF/ZIP verifier, toolchain preflight and SDK setup helper. See [v0.6 results](docs/TEST_REPORT_V06.md). Android APK and commercial game engines remain unbuilt and untested.

# v0.5 alpha — Runtime stability and native port launcher

New: mapped ROM input for compatible cores, single active core per process, safer battery save lifecycle with unchanged-save skip, four external NFS Android launch entries and multi-process ADB memory capture. See [external ports and profiling](docs/EXTERNAL_PORTS.md) and [v0.5 validation](docs/TEST_REPORT_V05.md). This is still a host-tested alpha, not an APK or a completed commercial game port. Previous sections are historical.

# v0.4 alpha — 4 GB quality envelope

Latest changes: native Bitmap copy, fixed-memory quality telemetry, advisory CLI, 1x/2x God of War preset export and verified-artifact staging. See [4 GB design](docs/4GB_QUALITY.md) and [v0.4 test report](docs/TEST_REPORT_V04.md). Older results below are historical. No Android APK or commercial game integration has been verified.

# NanoConsole ReGenesis — 0.3.0-alpha

Experimental open-source-ready Android frontend and native runtime targeting low-end ARM64 phones with 4 GB RAM. GPL-2.0-or-later is the proposed license for the new project code; verify ownership and upstream terms before publishing. No commercial game assets, executables, emulator cores from third parties, keys, or BIOS are included.

**This is not a completed port of NFS or God Hand. No Android APK was built or tested in the authoring environment.** The included original diagnostic core is a small grid with a movable square, audio tone and reset button, intended solely for frontend validation. It is not a retro console emulator. Optional mGBA integration has a build recipe, not verified gameplay. See [validation results](docs/TEST_REPORT.md) and [port matrix](docs/PORTS.md).

## God of War Collection extension

Independent launcher integration for the separately installed upstream port (`com.luisxl.gowcollection`), and original C++ graphics preset editor with CLI and Android JNI/SAF export. The low preset selects 1x / 30 FPS / VSync on / optional HD textures off. No upstream source or game data is included. This is not a new God of War engine or tested Android optimization. See [GOD_OF_WAR.md](docs/GOD_OF_WAR.md) for verified upstream facts, instructions, licensing and benchmark gates.

## Implemented

- C++ Libretro software-framebuffer session: dynamic loading of packaged libraries, bounded in-memory ROM, RGB565/XRGB8888/0RGB1555 conversion, stereo PCM and joypad callbacks, battery saves via temporary file and rename.
- Original diagnostic core and host tests (policy, mock core lifecycle and diagnostic core).
- Java Android-native Activity: file picker, portrait/landscape SurfaceView, buttons, digital gamepad keys, audio, stop/pause/resume, per-ROM SHA-256 save directory.
- Rust bounded cache library and conservative cache-budget function exposed to Java via C ABI/JNI. **The asset cache is not yet connected to a game allocator.** Adaptive resolution policy is tested separately; not yet wired to a renderer. No runtime Vulkan path, PS2 emulation, or texture repacking is implemented.
- Android build script, APK structure/signature/alignment checks, GitHub Actions build workflow and manual device smoke test.

## Quick start

1. Read [BUILD.md](docs/BUILD.md). Install Android SDK, NDK, Gradle and Rust on Linux/WSL2.
2. `bash scripts/test-host.sh` (use `REQUIRE_RUST=1` to require Rust tests).
3. Optionally build a reviewed mGBA core with `bash scripts/build-mgba.sh /path/to/mgba FULL_COMMIT_SHA`.
4. `bash scripts/build-apk.sh` produces a debug-signed APK under `dist/` if every check succeeds.
5. `bash scripts/smoke-device.sh` installs it on a USB-debug device; perform manual gameplay checks.

Without optional mGBA, the APK offers only the diagnostic mode and reports that the GBA core is missing. ROM import requires user-provided lawful GBA ROM. No network permission or account is required by the frontend. Do not import untrusted native libraries; cores must be vetted and packaged at build time.

## Publication

See [BUILD.md](docs/BUILD.md) for GitHub Actions and [CONTRIBUTING.md](CONTRIBUTING.md) for quality gates. Do not tag a stable release until game-specific and physical-device tests pass. GPL text is in `LICENSE`; see `THIRD_PARTY.md` before bundling anything upstream.

### v0.7: pinned GBA build candidate
`bash scripts/build-playable.sh` builds the pinned mGBA core and requires it in APK verification. CI uses this path. A device test is still required before describing it as playable. mGBA save autodetection compatibility is covered with a mock core, not actual game data.
