# Validation report — alpha

Environment: Linux host x86_64, GNU C++ 14.2.0, JDK 21 headers, CMake. No Rust toolchain, Gradle, Android SDK/NDK, adb or attached Android device available. GitHub DNS resolution failed from the execution environment.

| Check | Observed result |
|---|---|
| C++ Release configuration and compilation | PASS |
| Policy unit test (scale clamps, hysteresis, invalid inputs) | PASS |
| Libretro session mock test (missing library/ROM, video, audio, input, battery save persistence) | PASS |
| Diagnostic core test (>3,600 synthetic frames, video, input, audio and cleanup) | PASS |
| AddressSanitizer and UndefinedBehaviorSanitizer, same 3 tests | PASS; no errors reported by these test runs |
| JNI C++ syntax against host JDK headers | PASS; not Android linking |
| Shell syntax, Python compilation, XML manifest, YAML parse | PASS; not Gradle/Actions execution |
| Rust compilation/tests | NOT RUN: cargo missing |
| APK build | BLOCKED: ANDROID_SDK_ROOT missing; no APK generated |
| Android UI/lifecycle/audio/SAF | NOT RUN |
| mGBA core compilation and gameplay | NOT RUN |
| NFS and God Hand upstream ports | NOT IMPLEMENTED; sources not available locally |
| 4 GB physical device benchmark, feature parity, 16 KiB runtime | NOT RUN |
| GitHub publication and CI execution | NOT DONE |

The diagnostic test is synthetic and runs unpaced on the host; it is not an Android FPS benchmark. Host sanitizer tests do not prove an absence of bugs or vulnerabilities. The project still requires real hardware tests and actual port development. Cache budget display and adaptive-rendering policy do not imply reduced memory use or improved FPS in commercial games. See `test-logs/` for actual local test output.

## 0.3.0-alpha extension — 2026-12-10

| Check | Result |
|---|---|
| Release C++ tests (preset parser, CLI no-clobber, policy, mock session, diagnostic) | PASS 5/5 |
| Same tests under AddressSanitizer + UndefinedBehaviorSanitizer | PASS 5/5 |
| CLI fixture output / unchanged source / collision rejection | PASS |
| JNI C++ syntax with JDK 21 host headers | PASS, not Android link |
| Shell script syntax and manifest XML | PASS |
| Rust tests | NOT RUN, cargo absent |
| Android build script | BLOCKED, Android SDK root missing; no APK |
| Android external launcher and SAF export | NOT RUN |
| Upstream GoW engine recompilation, optimization and actual gameplay | NOT DONE; no authorized local engine build, no game modules or physical phone |
| Device snapshot script | NOT RUN, adb/device unavailable |
| GitHub repository publication | NOT DONE; no matching installed repository returned by search |

New logs: `host-release-v03.txt`, `host-sanitizer-v03.txt`, `gow-cli-v03.txt`, `android-build-v03.txt`. Previous logs are retained as historical evidence only. The preset is a real configuration transformation, not a game runtime or measured FPS improvement. The source is prepared for open-source publication under the existing proposed license, excluding the unlicensed upstream code.
