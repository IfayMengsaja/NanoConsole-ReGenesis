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

## Milestone 4: offscreen render target and frame locks
Probe #5 confirmed Mesa GLES3 pixel and texture validation plus Android cross-linking. This milestone adds a context-owned RGBA8 + D24 offscreen framebuffer, same-size reuse, transactional resize with old + new storage budget, top-first ARGB frame read/write rows, and aspect-correct letterbox blit to framebuffer zero. No EGL swap is performed. Resizing initializes new storage and discards old pixels only after allocation succeeds. The caller must change resolution at a valid frame boundary; adaptive policy is not integrated. Nominal bytes are 8 per pixel; driver memory and CPU staging are separate. An 8 KiB row buffer bounds frame-lock conversion; synchronous row readback may be slow and requires profiling. The draw caller owns viewport/scissor/texture state and must re-establish it as appropriate. The synthetic tests cover budget rejection, reuse, row orientation, letterbox, resize and offscreen draw. Render thread queue, EGL window lifecycle, multisampling, complete gfx.h integration, actual game and device performance remain pending.

## Milestone 5: bounded render-worker queue
Probe #6 passed framebuffer/texture/shader tests on Mesa and Android cross-compilation. This milestone adds a dedicated pthread worker, 64 queued slots, configurable payload-byte cap including the in-flight payload, FIFO ordering, copy-on-submit, blocking backpressure, completion tickets, sticky worker errors and orderly stop/drain. Metadata, allocator overhead and driver memory are outside the payload cap. The EGL probe creates/destroys its context on the worker and verifies 128 ordered GPU draws by reading pixels. The queue must not be called from its own worker; callers stop and join all producers/waiters before destruction. A hung GPU callback cannot be interrupted by this queue. The current API is a generic transport, not the full gfx.h adapter: texture IDs, frame locks, render target commands, EGL Android window/swap, and all original game code integration remain to be connected. No game FPS or physical Android test claimed.

## Milestone 6: upstream graphics API adapter
Probe #7 passed threaded EGL pixel validation. This milestone implements the gfx.h symbols over one render-worker-owned EGL pbuffer, texture manager, shader and two offscreen targets (display and mode). Commands are serialized and synchronous: only a small descriptor is copied, borrowed vertex/texture/frame data stays valid until completion. This avoids extra large copies but may stall per draw; asynchronous batching must be profiled later. Default resolution 960x540, configurable before open. Nominal display+mode budget 24 MiB including mode resize overlap; textures 64 MiB; VBO 8 MiB maximum. These exclude driver and other game allocations. Mode placement uses upstream scale/offset, preserves the display target, and supports top-first frame locks. The synthetic test invokes gfx.h directly, checks pixels, mode switching, present return/status, reopen and sticky failure. The optional vertex-space hook returns NULL, and PS3 timed gfx_stop is unsupported (returns 0). Pbuffer present does not provide physical vsync. Native Android window, lifecycle recovery, runtime logging/profiling/deterministic frame hooks, actual game integration and GPU measurements remain pending. The future runtime caller must check rg_gfx_ok and stop safely on errors. No playable NFS3 APK is produced.

## Milestone 7: Android window probe APK
Probe #8 passed all synthetic gfx.h adapter tests. The backend can now acquire an ANativeWindow reference before open and create an EGL window surface on its render worker. Present queries surface size, preserves aspect ratio, maps mode offsets, requests swap interval and reports swap failure. The independent Android app org.regenesis.nfs3probe uses JNI to display a moving synthetic 2x2 texture via the actual adapter. 540p/720p selection rebuilds the session. A process-wide single executor serializes sessions on pause/resume and surface recreation; cancellation is cooperative, so an in-flight EGL swap may finish or fail after surface destruction. There is no automatic context-loss recovery of live game state and a stuck driver can delay cleanup; physical lifecycle tests are required. The activity reports submission rate and PSS snapshots, not presentation FPS or game performance. The separate APK is debug signed, includes the upstream MIT notice and no commercial game assets or Internet permission. CI builds it after Linux regressions and cross-compilation; main ReGenesis APK is unchanged. Download NFS3-Android-window-probe artifact and install on ARM64 Android 8+ with GLES3. Test pause/resume, rotate, resolution toggle, and airplane mode. Audio/input and actual game runtime remain pending.

## Milestone 8: AAudio adapter
The standalone Android GLES probe now links libandroid. The new audio.h backend requests exact stereo PCM I16 at 11025, 22050 or 44100 Hz using shared AAudio API 26. Open failure permits the upstream mixer's existing silent fallback. Partial writes are bounded by a 250 ms requested deadline and 64 attempts; sticky failures must be checked by the future runtime owner. Queued frames are endpoint estimates, not acoustic latency. Host tests use mock sinks; the ARM64 audio probe submits 17640 frames of a quiet synthetic tone. No game audio assets, physical execution, runtime integration or audio benchmark are claimed. The separate window APK remains graphics-only.

## Milestone 9: Rust-first migration
See [Rust-first migration](../../docs/RUST_MIGRATION.md). Existing C ABI retained, but the render queue and PCM write core now execute Rust code.


## Milestone 10: Rust input core and Android input adapters
The Rust runtime now owns fixed-capacity keyboard state, separate DirectInput and window-message event queues, two logical gamepad slots, touch/physical pad merging, split-screen state and focus-loss release. Polling is allocation-free; event queues are 256 transitions and drop new events on overflow while current state still updates. The Android Java bridge only translates platform KeyEvent/MotionEvent into the stable C ABI. TouchControlsView draws a lightweight transparent virtual controller and supports multitouch steering, accelerator, brake and four face buttons. Physical controller mapping supports standard Android gamepad buttons, left/right sticks, triggers and hats; maximum two controllers are accepted. The probe is still not a playable game: these Rust input functions are not yet wired into upstream dinput.c / input.h nor does the renderer execute a car. No wheel force feedback or OSK is claimed. Pause and surface destruction clear held keys/pads. Tests cover event queues, clamping, merge, second pad, disconnect and focus loss.

## Milestone 11: upstream DirectInput host-input adapter
The Android port now provides a C adapter implementing the pinned upstream `src/runtime/input.h` ABI over the Rust input core. The adapter preserves both independent key-transition queues, the 16-button pad layout, player-two polling and split-screen routing. Before split-screen is acquired, both available pads can drive the primary pad as the upstream contract specifies; after it is acquired, pad two is routed exclusively to player two. Android's virtual first pad remains connected while idle so DirectInput enumeration at game startup can see it. Host CI executes a C integration probe against the actual upstream header and Rust static library; the Android APK compiles the adapter and the ARM64 standalone probe cross-links it. Rumble, steering-wheel force feedback and Android IME/OSK intentionally report unavailable/no-op in this milestone. This validates the input ABI boundary, not a playable game: the adapter is not yet included in a complete lifted-game build, and no actual NFS III gameplay or physical controller session is claimed.


## Milestone 12: app-level AAudio smoke test
The separate Android window probe APK now links the AAudio backend and exposes a small test button that submits a 440 Hz stereo PCM tone at 44.1 kHz from a background executor. It checks the backend health and waits for the estimated output queue to drain, then closes the stream. Audio is stopped asynchronously when the Activity pauses or is destroyed. This is an application-context smoke test for AAudio initialization, PCM writes and lifecycle cleanup; it is synthetic audio, not the NFS III mixer, sound effects, music or gameplay audio. The standalone ARM64 audio probe remains available for ADB testing. Device speaker output, Bluetooth routing, latency, underrun behavior and physical-device lifecycle still require testing on actual Android hardware. A successful CI APK build proves linking/packaging only, not that audio was heard.


## Milestone 13: Rust SPSC audio ring and callback-driven AAudio
The audio producer no longer calls blocking `AAudioStream_write` while holding a platform mutex. A fixed 16,384-frame stereo PCM ring (64 KiB) is owned by Rust. The game/mixer thread is the single producer; the AAudio data callback is the single consumer. Both sides copy into preallocated storage with acquire/release atomics; callback reads never allocate, lock, log or call JNI. The ring is bounded: when full, newest producer frames are dropped and counted; if the callback requests more frames than available, the remainder is zero-filled and counted as underrun frames. The queue does not block the game thread. Stream lifecycle operations are serialized separately and stop the stream before resetting the ring. This is a host audio transport primitive, not yet a full integration of the upstream `eacsnd.c` game mixer. CI validates ring wraparound, capacity, overflow accounting, underrun silence and builds the ARM64 AAudio backend. Device callback timing, actual audible output, resampling on devices that negotiate a different sample rate, long-session underruns and game sound-module integration still require physical-device validation. The 64 KiB ring is a fixed audio buffer, not a total audio RAM budget.


## Milestone 14: upstream NFS III sound module connected to the Rust PCM ring
The pinned upstream `src/sound/eacsnd.c` is now compiled into a dedicated integration probe on both host and Android ARM64. The probe registers the actual upstream `_iSNDdirect*` exports, supplies mock guest mixer callbacks using the upstream callback ABI, invokes the real `directstart` and `directserve` service path, and verifies the 100 Hz sound tick, 80 ms mixer quantum, stereo PCM and queue delivery. The host variant uses a deterministic sink backed by the same Rust ring; the Android ARM64 variant links the real AAudio callback backend and can be run with ADB on a physical device. No generated game code or copyrighted game assets are included. CI host success proves the original sound module calls into the Rust ring correctly; Android cross-compilation proves link compatibility only. Actual audio playback on a device, all music/effects, long-session latency, Bluetooth routing and game-level lifecycle still require physical testing.

The AAudio lifecycle was also hardened: in-flight producers and callbacks are counted, the backend marks itself unhealthy before shutdown, waits for writers, closes the stream, waits for callbacks to leave, and only then resets the Rust ring. This prevents ring reset from racing a producer or callback during normal stream close. The callback continues to avoid allocation, mutexes, logging and JNI.


## Milestone 15: private game validation and static-lifter preparation
The Rust runtime now includes a streaming SHA-1 validator for the exact Modern Patch v1.6.1 executable (1,698,304 bytes; SHA-1 `7cffdefea76042c5bdc29b3f44c916ce5fbfc87c`) and checks the required `fedata/` and `gamedata/` directories. A separate owner-local Python preparation tool performs the same checks, refuses game folders inside the Git repository, requires output under ignored `_work/`, checks the upstream `capstone` and `pefile` dependencies, and invokes the pinned upstream lifter into private generated C. It writes a manifest containing executable and generated-file hashes but does not copy game assets. The generated C is derived from the commercial executable and must never be committed or uploaded. CI tests synthetic fixtures and rejection paths only; it does not include or fabricate a commercial executable, and it does not claim the Android runtime can launch the lifted game yet.

Owner-local usage (Linux/WSL with the upstream NFS3 source already checked out at the pinned revision and Python dependencies installed):
```sh
python3 -m pip install capstone pefile
python3 ports/nfs3/prepare_private_game.py --game-dir "/path/to/your/NFS3/game" --check-only
python3 ports/nfs3/prepare_private_game.py --game-dir "/path/to/your/NFS3/game"
```
The selected game folder must contain the exact patched `nfs3.exe`, `fedata/` and `gamedata/`. The tool does not download game data or patch archives. Generated files remain in `_work/nfs3-private/`.


## Milestone 16: pinned Modern Patch executable and private upstream checkout
The provisional SHA-1/size check has been replaced with the SHA-256 fingerprint used by the pinned upstream NFS3 disc importer: `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`. The Rust validator implements streaming SHA-256 and accepts case-insensitive `nfs3.exe`, `fedata`, and `gamedata` names. Symlinked executable files are rejected. The old result-code slot for executable size remains reserved for ABI compatibility.

The upstream lifter is not copied into this repository. Run `bash scripts/fetch-nfs3-upstream.sh` to check out the clean MIT-licensed `Buyukcaglar/NFS3` revision into ignored `_work/upstream/NFS3`. The preparation script uses that exact checkout, stages a private copy of the original FEDATA/GAMEDATA plus the extracted Modern Patch, and keeps generated C in ignored `_work/nfs3-private/gen/`.

Extract the uploaded patch locally with 7-Zip, then run:

```sh
sudo apt install p7zip-full
7z t ~/Downloads/nfs3_modern_patch_v1.6.1.7z
mkdir -p ~/Downloads/nfs3_modern_patch_extracted
7z x ~/Downloads/nfs3_modern_patch_v1.6.1.7z -o"$HOME/Downloads/nfs3_modern_patch_extracted"
bash scripts/fetch-nfs3-upstream.sh
python3 -m pip install capstone pefile
python3 ports/nfs3/prepare_private_game.py --game-dir "$HOME/Games/NFS3-original" --patch-dir "$HOME/Downloads/nfs3_modern_patch_extracted" --check-only
python3 ports/nfs3/prepare_private_game.py --game-dir "$HOME/Games/NFS3-original" --patch-dir "$HOME/Downloads/nfs3_modern_patch_extracted"
```

The check-only command confirms the executable fingerprint and directory layout. It does not prove the game has been fully integrated with Android. The lifting command generates private code; it does not yet produce a playable APK. Never commit or upload `_work/`.

## Public runtime link gate (2026-12-11)
The new build-runtime-link.sh attempts to link the actual pinned public
runtime, x86 helpers, guest allocator/scheduler, DirectInput, native thrash
renderer, eacsnd mixer, Android/POSIX platform and RGPK kernel overlay as
one standalone probe. The fixture invokes genuine Win32 HLE CreateFileA,
ReadFile, SetFilePointer, GetFileSize, CreateFileMappingA and MapViewOfFile
exports; compares raw and packed cross-block bytes, rejects corrupt RGPK
and invalid view offsets. No guest entry, lifted commercial code, game
assets or game session is included. The public probe uses an explicit
offline-only networking backend that fails connections and opens no socket;
LAN and online support remain upstream features, not removed from upstream.
Host audio is a mock sink; ARM64 links AAudio. This does not prove real
renderer/mixer execution in this combined probe or commercial game support.
CI must confirm linking and execution; Android device test remains pending.

Run #67 failed to link seven game-specific symbols referenced by native.c.
Public probe-only fail-fast definitions now permit testing the public HLE
boundary without game code. Any invocation aborts; they are not implementations
and must never enter a playable build. See ../open-racing for licensed alternative
asset preparation. Open assets cannot substitute for the original PE or proprietary
NFS3 archives without a separate format conversion/engine project.

## Original disc and asset preservation
Owner-local trusted ISO/BIN/CUE or installed folder supported by original_import.py.
Only a single zero-offset CUE data track is accepted. Upstream ISO extractor
is used; it is not a hardened parser for hostile images. No installer executes.
Original disc file bytes are unchanged; extracted filenames are normalized by
upstream ISO parser. Installed folder retains names. Optional extracted Modern
Patch 1.6.1 creates a separate game tree and reports changes to original data;
exit 2 if existing FEDATA/GAMEDATA bytes differ. New patch data is reported.
Review report before lifting. No game binary or assets are downloaded in CI.

    bash scripts/fetch-nfs3-upstream.sh
    python3 ports/nfs3/original_import.py /private/NFS3.iso _work/nfs3-edition
    # optional: add --patch-dir /private/modern-patch to a NEW output
    cargo build --locked --release --manifest-path runtime/Cargo.toml --bin rg-pack
    python3 ports/nfs3/preserve_assets.py pack _work/nfs3-edition/original _work/nfs3-archive --rgpack runtime/target/release/rg-pack
    python3 ports/nfs3/preserve_assets.py restore _work/nfs3-archive _work/nfs3-restored --rgpack runtime/target/release/rg-pack

Archive keeps every regular file and empty directory, uses raw when smaller,
verifies SHA-256 and exact Rust RGPK bytes. No permission/timestamp preservation.
Archive is not yet a transparent filesystem; keep the input. Do not publish
private reports, archives or lifted code. Lazy RGPK buffers reduce idle memory,
not maximum per-handle capacity. Run #68 duplicate wheelfx_force fixed by
selecting upstream definition in combined probe; standalone mock remains.
CC0 assets are fixtures only, not game replacements. No phone benchmark yet.
