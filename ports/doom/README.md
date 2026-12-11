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
