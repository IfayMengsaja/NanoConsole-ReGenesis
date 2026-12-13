# Emulator run (not a device test)

Date: 2026-12-11. Build: CI APK from `main` after PR #4 (`NanoConsole-ReGenesis-apk-only` artifact).

| Item | Value |
|---|---|
| Emulator | MEmu, Android 9 (API 28), 1600x900, 6 GB RAM, x86_64 host with ARM translation |
| Installs and starts | yes, no crash in logcat |
| Launcher | renders; card focus, ring and dock work (tap tested through adb) |
| Game view | landscape pad around the built-in diagnostic core; core draws grid and moving square |
| PSS, diagnostic session after 20 s | about 48.6 MB total (Java heap 7.1 MB, code 6.8 MB, other private 23.9 MB, system 10.6 MB) |
| Jank, same session | 14 of 71 rendered frames (19.7%) |

What this does and does not show:

- It shows the CI APK installs, the UI works, the native bridge loads (translated ARM64) and the Java/native split stays small.
- It does not show phone performance. ARM translation on an x86 host, software GL and a desktop CPU make both PSS and frame timing unrepresentative.
- No commercial game, GBA ROM or WAD was run in this first session (see the 2026-12-13 update for Freedoom).
- Animation motion (intro, focus scale, screen crossfade) is in code and was seen only as end states in captures.

Repeat on a real 2-4 GB ARM64 phone before quoting any memory or FPS number.

## Update 2026-12-13: Freedoom through the DOOM screen

Build: CI APK from `main` after PR #18. Same MEmu setup, ARM translation, 1600x900.

Content: Freedoom 0.13.0 `freedoom1.wad` (28,795,076 bytes), taken from the project's GitHub release. The release zip matched the SHA-256 in the project's published CHECKSUM file (`3f9b264f...688f59`). Freedoom is free content under a BSD licence. It was imported through the in-app "Import IWAD" picker and is not stored in this repository.

| Item | Result |
|---|---|
| Import through the system picker | worked, no preflight error |
| Engine start | PrBoom core draws the Freedoom attract demo; scene and monsters change between captures |
| Touch pad | a 300 ms press on Menu opened the Freedoom menu; three presses on Use started a new game (health 100%, ammo 50); holding the left pad button turned the view |
| Crash in logcat | none seen (no FATAL EXCEPTION or SIGSEGV after the run) |
| PSS of the `:doom` process, after about 3 min | about 120 MB total (Native Heap about 107 MB size, 98 MB allocated). Single sample, emulator |

Limits:

- A very short `adb input tap` on a pad button was not seen by the game; a 300 ms press was. The pad samples button state per frame, so this is a property of the test method, but real fingers hold longer than 300 ms only sometimes. Worth a check on a phone.
- Audio was not checked. Saving and loading a game was not tried.
- `dumpsys gfxinfo` reports 0 frames for this process because the game draws on a SurfaceView, so no jank figure exists for this run. No FPS number is claimed.
- ARM translation on an x86 host. This says nothing about phone speed or memory.
- Only Freedoom was run. No commercial WAD, GBA ROM or other game has been run.

![Freedoom in the DOOM screen on MEmu](media/memu-freedoom.png)

## Update 2026-12-13 (later): analog stick on the DOOM screen

The four arrow buttons were replaced by a glass analog stick (design: FigCraft v3 page, "In-game / DOOM analog"). CI APK from the `doom-analog` branch, same MEmu setup, Freedoom 0.13.0.

- The knob followed a held adb drag (captured off-centre, up and right) and returned to the centre after release.
- With the stick held up and right in a new Freedoom game the view moved forward and the player walked into a monster and died, so the direction bits reach the engine.
- The core reads digital buttons, so the stick is 8-way with a dead zone, not true analog speed. Pushing to the rim also holds Run. Nothing here shows how it feels under a real thumb.
- Not checked: stick plus Fire at the same time with two fingers (adb cannot do multi-touch here), portrait layout of the stick, the DOOM screen on a 320 dp phone.

![Analog stick on MEmu](media/memu-doom-analog.png)

## Update 2026-12-13 (later still): game stage, GBA path

CI APK from the `game-stage` branch (PR 21), MEmu as before. Designs: FigCraft v3 page, frames "In-game / DOOM stage (v4 glass)", "In-game / GBA stage (v4 glass)" and "Launcher / DOOM screen (v4 hero)".

- **GBA path run with a free ROM.** `hello.gba` (1,300 bytes, SHA-256 `38aed48b67bc0f701e8aa222b0c3334bd306bd29888707bb7224d81f5576c264`) from the MIT-licensed `jsmolka/gba-tests` repository, imported through the picker. mGBA drew "Hello world!" and the stage showed `PSS 52 MiB` (single sample). The ROM is a graphics test; it ignores input, so no button was checked against a game. Audio and saves were not checked. The ROM is not in this repository.
- **Stage.** The picture keeps its aspect ratio in a rounded glass bezel with a halo in the game colour (red for DOOM, blue for GBA), plus a title chip, a live memory chip, and a boot overlay (cover, name, pulse) until the first frame. The overlay faded too fast to capture on this emulator, so its look is unchecked.
- **Controls.** Glass pill and round buttons, pressed state darkens, short haptic tick on touch-down (haptics not testable on the emulator). DOOM: Fire is now a large round button. GBA: a cross D-pad drawn as one shape; a held touch on its up arm lit that arm.
- **Rounded corners on the surface.** The game surface was clipped to rounded corners on Android 9 (emulator). Older Android versions may stay square.
- **Portrait, 320 dp wide (emulator `wm size 540x960`, density 270, restored afterwards).** A first build lost the picture there because a weighted spacer in the pad columns took all the height; fixed (spacer only in landscape) and re-checked with the GBA ROM: strip, stage, Select/Start and both pad columns fit.
- Not checked: DOOM audio and save/load, multi-touch (stick plus Fire, D-pad plus A), DOOM stage in portrait, other themes on the stage, a physical phone.

![DOOM stage on MEmu](media/memu-doom-stage.png)
![GBA stage on MEmu, up arm held](media/memu-gba-stage.png)
![DOOM screen on MEmu](media/memu-doom-launcher.png)
- **Test button (control test core).** The strip and boot overlay now say "Control test", not GBA. Two runs on MEmu: the first ended with "Error: Audio sink stalled" (AudioFlinger logged a buffer timeout at the same moment), the second ran steadily (`PSS 48 MiB`). Cause not investigated: it may be emulator audio timing right after install, or the 250 ms stall limit in `AudioPump` being strict. A stall ends the session, so this needs a look on a phone.
- **Classic Light on the stage.** Chips, tag, dock and pills read well on white. The first light capture showed the D-pad, Stop and Save icons nearly invisible (white on white); fixed (ink colour follows the theme), re-checked in the next capture.

## Update 2026-12-13 (night): DOOM save/load and audio, audio-stall recovery

CI APK from the `audio-stall` branch, Freedoom 0.13.0, MEmu.

- **Save and load worked.** From the game menu (Menu, stick down to Save Game, Use), slot 1 was saved: `files/doom-saves/<id>/game/prbmsav0.dsg` appeared in the app's private storage. After walking away from that spot, Menu then Load Game listed the slot as `SAVE0`; loading it put the view back exactly where it was saved (same frame as at save time). One slot, one level, one run.
- **Audio reaches the mixer.** While DOOM ran, `dumpsys audio` listed an `AudioTrack` with `USAGE_GAME` in state `started`, and `dumpsys media.audio_flinger` showed that track active at 44.1 kHz with frames being consumed. It also showed 45,818 underrun frames after about 8 s on this emulator. Nobody listened to the output, so whether it sounds right is unchecked.
- **Audio stall no longer ends the session.** A stalled `AudioTrack` write (250 ms without progress) used to throw and stop the game; it now pauses, flushes and restarts the track and counts the reset (shown as `audio resets` in the telemetry line). Cancellation and invalid writes still end the session; the unit tests for that are unchanged and pass. I could not provoke a stall again on MEmu, so the recovery path itself has not run.

![Load Game menu listing the saved slot](media/memu-doom-load.png)

## Update 2026-12-13 (later): GBA input proof with a free game

`Pong-Homebrew-GBA.gba` (8,884 bytes, SHA-256 `3c850319ddef6d237756dd64b85ddf3b75bf7c096feb2408ed1b2dd0a05a0158`) from the MIT-licensed `ZeroDayArcade/Pong-Homebrew-GBA` repository, imported through the picker on MEmu with the APK from PR 22. It is not in this repository.

- It drew its menu and then a pong match (a point was scored on both sides; the CPU side won the first game while the paddle was not steered).
- A held Down on the cross D-pad moved the menu cursor from PLAY GAME to SETTINGS, and a held Up moved it back. Start started a match. So D-pad and Start bits reach mGBA through the new controls.
- Not checked: A, B, L, R, Select in a game; moving the paddle on purpose (the held-touch timing with adb was too coarse to steer it); audio; saves.

![Pong on the GBA stage on MEmu](media/memu-gba-pong.png)

### External port cards and launch (stand-in test)

The tag pill on each external-port card now says `installed` or `not installed` (package check, refreshed when the launcher resumes). No upstream port APK was downloaded or run. Instead a tiny stand-in APK that I wrote (package `com.nfsu1.androidevolved`, one screen of text, not committed) was installed on MEmu:

- Before: the NFS Most Wanted card read `EXTERNAL PORT · NOT INSTALLED`. After launching the stand-in once and pressing Back, it read `EXTERNAL PORT · INSTALLED`.
- Play on that card opened the NFS list with `Underground · detected` and the other three `not detected`; choosing Underground brought the stand-in to the front.
- This only proves the launcher side (detection, list, launch). MEmu is Android 9, which does not enforce package visibility, so the `<queries>` entries are not exercised; check on Android 11+. Whether any real port runs, and how, depends on the upstream APK and your own game files; none was available here.
- Cards with no package (NFS III probe, Metal Gear Solid 3, God Hand) show no badge. Metal Gear Solid 2 uses `jp.konami.mgs2hd.shield`; Metal Gear Solid 1 goes through DuckStation from the Ports list.

![NFS card after the stand-in was installed](media/memu-port-installed.png)

### God of War Collection port opened from ReGenesis (real upstream APK)

The upstream APK `GodOfWarCollection-Android-v0.1.5.apk` (package `com.luisxl.gowcollection`, SHA-256 `f95c4ece…ad87`, debug-signed, arm64-v8a, minSdk 28, requires Vulkan 1.1) was supplied by the project owner. It asks for storage, internet and install-packages permissions; it was installed on the MEmu emulator only, after reading its manifest.

- The card tag changed to `EXTERNAL PORT · INSTALLED`, Play showed the 4 GB preset note, Open Port started the port's own launcher (splash, then the main screen).
- The port's screen reads "Copy the God of War Collection folder from the PC to the phone · missing: the folder God of War Collection". Install the game / Play stays disabled until the owner's own copy of the game is in that folder.
- Not tested: the game itself (no game files here, and none were taken from third-party download sites), Vulkan rendering on this emulator, performance, memory.

![The port's own launcher, waiting for the user's game folder](media/memu-gow-port-launcher.png)
