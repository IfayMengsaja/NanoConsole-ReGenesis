<div align="center">

<img src="docs/media/app-icon.png" width="96" alt="NanoConsole app icon">

# NanoConsole ReGenesis

**An offline, low-memory Android game console frontend. Rust + C/C++ native runtime, thin Java shell.**

`v0.9.0-alpha` · ARM64 · Android 8.0+ · GPL-2.0-or-later · no ads, no network permission

<img src="docs/media/screenshot-launcher.png" width="480" alt="Launcher on an Android 9 emulator"> <img src="docs/media/screenshot-controls.png" width="480" alt="Touch controls with the built-in diagnostic core">

<sub>Real screenshots from a MEmu Android 9 emulator (1600x900) running the CI-built APK. The game view shows the built-in diagnostic core, not a commercial game. Not yet tested on a physical phone.</sub>

Design sources (FigCraft, `design/`): <img src="docs/media/design-launcher-classic-light.png" width="240" alt="Classic Light mockup"> <img src="docs/media/design-launcher-amber-crt.png" width="240" alt="Amber CRT mockup">

</div>

## What it is

ReGenesis loads emulator cores and ports inside one small app and keeps memory use predictable. It targets 4 GB phones first, then tries to go lower. It ships no commercial game data. You bring your own ROMs, WADs and disc images.

## Design (v3, liquid glass)

Designed in FigCraft first (`design/NanoConsole-ReGenesis-UI.figcraft`, page "v3 Liquid Glass"). These are design mockups, not device screenshots.

![Launcher design](docs/media/design-launcher-liquid-glass.png)
![Splash design](docs/media/design-splash.png)

### Captured on the MEmu emulator (1600x900, landscape)

Real captures of the alpha APK from CI, not mockups. MEmu is an emulator, so these say nothing about phone speed or memory. No game was run.

![Splash on MEmu](docs/media/memu-splash.png)
![Retro Night launcher on MEmu](docs/media/memu-launcher.png)
![Amber CRT on MEmu](docs/media/memu-amber-crt.png)
![Classic Light, List layout on MEmu](docs/media/memu-classic-light-list.png)
![DOOM stage on MEmu](docs/media/memu-doom-stage.png)
![GBA stage on MEmu](docs/media/memu-gba-stage.png)

- Glass surfaces: translucent fill, hairline edge and a faint specular band. The app draws them without a blur pass, so they cost no extra memory. FigCraft uses a real background blur.
- The upper backdrop glow takes its colour from the focused cover.
- Titles use Chakra Petch (SIL Open Font License, `docs/licenses/`), body text uses the system font.
- Short splash on a cold start. It is skipped when system animations are off and when the screen is recreated.
- Touch targets in the dock are at least 44 dp.

## Pick your look

Open **Appearance** on the launcher. Changes apply immediately and are stored on the device.

| Theme | Feel |
|---|---|
| Retro Night | dark navy, green accent |
| Classic Light | light, blue accent |
| Amber CRT | warm monochrome |

Layout: **Carousel** (console-style row of game cards with a focused title) or **List**. Cards are drawn gradients, not bitmaps, so they add no image memory.

## Status (honest version)

| Area | State | Evidence |
|---|---|---|
| GBA (mGBA core) | CI host tests, battery save, Java playback path | Not tested on a physical phone |
| DOOM (PrBoom core) | Freedoom host smoke test passes; runs in its own process | Needs a local IWAD; no device FPS yet |
| NFS III | Runtime probes, Rust RGPK asset reader, GLES/AAudio/input adapters | Does not run the real game or a race yet |
| God of War | External launcher + preset editor | Not a native port |
| NFS Underground / UG2 / MW / Carbon, God Hand, MGS | Launch external ports you install | No full game verified in this APK |
| Bloodborne, The Last of Us | Research only, see [feasibility](docs/FEASIBILITY_BLOODBORNE_TLOU.md) | No 2–4 GB claim is made |

All RAM and FPS numbers in the docs are **targets** until measured on real devices. Compiling is not the same as playable.

## Art

Cards, app icon and pad skins come from `docs/media/art/` (generated from [the art brief](docs/CODEX_IMAGE_PROMPT.md); original, text-free, generic symbols). Cards and the app icon ship in `res/drawable-nodpi`: four 320x400 cards decode to about 2 MB. Pad buttons and backdrops are drawn in code, which costs no bitmap memory, so those PNG/WebP files are kept only as design sources.

## Memory approach

- Rust for asset packs (RGPK: lossless, seekable, CRC-checked blocks), audio ring, input and render queue.
- C/C++ for the libretro session and graphics/audio adapters.
- Java only where Android requires it: file picker, lifecycle, surface. No AppCompat, Material or Compose.
- Compression never changes game bytes. Packed and original files must hash the same.

## Build

```sh
bash scripts/check-toolchain.sh
bash scripts/test-host.sh
WITH_DOOM=1 bash scripts/build-playable.sh
```

Linux (or CI) is required for the full Android build. See [BUILD.md](docs/BUILD.md).

## Docs

[Build](docs/BUILD.md) · [Ports](docs/PORTS.md) · [External ports](docs/EXTERNAL_PORTS.md) · [4 GB design](docs/4GB_QUALITY.md) · [Low-RAM research](docs/LOW_RAM_PORTS.md) · [Device validation](docs/DEVICE_VALIDATION.md) · [Emulator run](docs/EMULATOR_RUN.md) · [Port sources](docs/PORT_SOURCES.md) · [Changelog](CHANGELOG.md) · [Third-party notices](THIRD_PARTY.md)

## Legal

Bring your own legally obtained content. The app downloads nothing and bundles no copyrighted games. Upstream cores keep their own licenses.
