# DOOM / PrBoom standalone ARM64 probe — 2026-12-11

The original id Software DOOM source remains the reference, but a maintained
libretro software-rendering port fits ReGenesis's existing Session ABI better.
Pinned upstream: https://github.com/libretro/libretro-prboom/tree/ab781e69a8bdb1e8b086df960b09a786f69850f1
GPLv2 engine; use a legally obtained IWAD or Freedoom. No commercial game data
is included. Engine resource prboom.wad is embedded in this pinned upstream.

## Build and test
On Linux with Android NDK 28.1.13356709 and GNU awk installed:
    bash scripts/build-prboom-probe.sh
    python3 -m unittest discover -s ports/doom -p 'test_*.py'
    python3 ports/doom/wad_preflight.py /private/doom.wad

The build is isolated from the existing GBA APK. It checks ARM64 ELF, 16 KiB
LOAD alignment, and required libretro exports, then stages the core, upstream
source, GPL notice, and checksums under build/prboom-probe-<revision>/dist.
This is a recipe, not evidence that cross-compilation has passed yet.
The IWAD checker uses one 16-byte directory entry at a time, caps input at
64 MiB and 131072 lumps, and rejects invalid ranges. It intentionally supports
only standalone IWADs. It does not validate game semantics or prove safety.
Inputs must be immutable private local copies; don't run arbitrary mods.

## Next frontend integration gate
- Keep the IWAD in a stable per-content private directory (not a random GBA
  temporary filename). Separate saves, no commercial asset distribution.
- Verify legacy option negotiation: prboom-resolution=320x200;
  prboom-mmap_wads=enabled as an opt-in A/B test (default is disabled).
  Do not claim lower resident memory until measured; mmap can page fault.
- Test real core using Freedoom or owner-local IWAD, controls, video/audio,
  menu, save/reload, and lifecycle in a separate process first. The existing
  Session's battery.srm API is insufficient to prove Doom savegame support.
- Preserve simulation speed; measure original 35 Hz game ticks independently
  of presentation rate. Test physical 2/3/4 GB Android devices with PSS,
  frame pacing and thermal soak. No FPS or RAM savings are claimed yet.

References: https://docs.libretro.com/library/prboom/
https://github.com/id-Software/DOOM
https://developer.android.com/games/optimize/memory-reduction

## Real-core host integration gate (added 2026-12-11)
The existing C++ Session now supports explicit DoomBaseline and DoomMapped
profiles, selecting only options advertised in legacy libretro negotiation.
Default profile (GBA) keeps existing behavior. Resolution 320x200, RGB565,
single render thread; only WAD mmap differs between profiles. Run on Linux:

    sudo apt-get install freedoom time
    bash scripts/test-real-prboom.sh /usr/share/games/doom/freedoom2.wad

CI builds the pinned Linux core and uses the distro's free IWAD. Each mode
runs in a fresh process with isolated save path and 600 frame calls. It checks
negotiated options, changing video, stereo PCM, and final completion marker;
reports peak host RSS and p95 retro_run wall time. This is a smoke test, not a
proof of completing a level, correct controls, save/reload or phone performance.
No WAD is published. Android launcher integration remains gated on results.

## Run #3 diagnosis
CI 48692184988: IWAD preflight and host compilation passed, baseline died
with signal 11 before reporting completed frames. RSS of the crashing
process is not a game benchmark. Added libretro logging, explicit classic
controller selection, lifecycle markers, optimized debug-symbol builds and
GDB backtraces on failed smoke tests. Both modes now run even if one fails;
the job remains failed if either fails. These are diagnostic improvements,
not evidence the original crash is fixed. Do not expose the engine through
the main APK until the real-core gate passes.

## Android combined alpha v0.9 (2026-12-11)
Host run 48692984291 passed both modes (600 frames each, 294 distinct
frame hashes, nonzero PCM on all 600 frames). Peak RSS baseline 74920 KiB,
mapped 74972 KiB; p95 retro_run 1.01162 vs 1.01591 ms. No demonstrated memory
savings in this host fixture; baseline is default. WITH_DOOM=1 builds both
cores in APK; CI verifies both ELF libraries. DoomActivity runs in a private
:doom process, imports a bounded 64 MiB standalone IWAD with structural
checks, stages a stable game.wad basename, uses content-hash save directories,
and exposes classic controls. Save/load via the engine menu (not GBA battery
save). No WAD bundled. Device execution, in-game save/load, crash recovery and
sustained PSS/FPS still need physical validation; this is an alpha integration.
