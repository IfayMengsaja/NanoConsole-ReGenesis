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
- No commercial game, GBA ROM or WAD was run. GBA and DOOM paths are still only covered by host tests.
- Animation motion (intro, focus scale, screen crossfade) is in code and was seen only as end states in captures.

Repeat on a real 2-4 GB ARM64 phone before quoting any memory or FPS number.
