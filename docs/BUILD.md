# Build and install

## Supported build environment
Linux x86_64 or WSL2 Ubuntu on Windows; macOS is untested. Install JDK 17, Rust stable (rustup), Git, Python 3, Gradle 8.10.2, Android command-line tools, platform-tools and CMake. These are pinned Android build versions for an initial baseline, not the latest versions:

```bash
export ANDROID_SDK_ROOT="$HOME/Android/Sdk"
export ANDROID_HOME="$ANDROID_SDK_ROOT"
export PATH="$ANDROID_SDK_ROOT/cmdline-tools/latest/bin:$ANDROID_SDK_ROOT/platform-tools:$PATH"
sdkmanager --licenses
sdkmanager 'platforms;android-35' 'build-tools;35.0.0' 'ndk;28.1.13356709' 'cmake;3.22.1' 'platform-tools'
rustup target add aarch64-linux-android
REQUIRE_RUST=1 bash scripts/test-host.sh
bash scripts/build-apk.sh
```

Use an installed Gradle 8.10.2; there is no bundled Gradle wrapper JAR. Gradle and SDK setup may need Internet on the build computer; the installed app is designed to work offline. The optional GBA core can be built from a clean local checkout of https://github.com/mgba-emu/mgba pinned to a reviewed full commit SHA; use `scripts/build-mgba.sh`. The v0.7 GitHub Actions pipeline includes pinned mGBA 0.10.5 (see scripts/mgba-revision.txt). Local build-apk.sh alone can still create a diagnostic-only APK. Use build-playable.sh for the GBA candidate. The core build recipe has not been run here. Only package builds that pass license audit, ELF alignment and actual device tests. A successful build does not establish runtime compatibility. Debug APK signing is for testing, not stable distribution.

Output: `dist/NanoConsole-ReGenesis-alpha-arm64.apk`, `dist/SHA256SUMS`. The script checks APK signature, zip alignment, architecture and ELF PT_LOAD segment alignment. The installer must support ARM64 (64-bit Android userspace), API 26+. No ARMv7 binary in this version. 16 KiB checks are static and not evidence of runtime support.

## GitHub Actions (no local Android toolchain needed)
1. Create a new repository on GitHub named `NanoConsole-ReGenesis`. Publish new project source only; do not upload ROMs, original game executables, proprietary assets, keystores, or unauthorized upstream code.
2. From the extracted project root, run:

```bash
git init -b main
git add .
git commit -m "Initial ReGenesis experimental frontend"
git remote add origin https://github.com/YOUR_USERNAME/NanoConsole-ReGenesis.git
git push -u origin main
```

3. Open Actions > **Native tests and Android alpha APK**. After a successful run, download the `NanoConsole-ReGenesis-alpha-arm64` artifact, unzip it, and install the APK. The workflow builds the pinned mGBA revision by default and rejects an APK missing that core. Inspect logs; failure must not be treated as a release. Optional mGBA source and notices are archived with the artifact. Review all submodules and third-party notices before redistribution.
4. Keep artifacts labeled alpha. Use a private signing key (not committed) for future stable release builds. Manually publish only after passing the device test checklist. See https://docs.github.com/actions and https://developer.android.com/guide/practices/page-sizes.

## Device test
Connect a real ARM64 4 GB Android phone with USB debugging. Run `bash scripts/smoke-device.sh`. Then test offline in airplane mode, open diagnostic mode, direction keys, A (tone/color), Start (reset), Stop, background/resume, rotate and repeat. If the optional core is present, import a legal GBA test ROM and check video, audio, controller mapping, sustained timing and battery save persistence. Run for at least 60 minutes, measure PSS and frame-time percentiles; record chipset, OS, version, thermal state, installed size and logs. Do not compare diagnostic frame rate with commercial games. NFS and God Hand require separate ports and regression tests, not just this frontend.

## v0.3 God of War extension

The same APK compiler now includes the JNI preset editor and launcher button, not the upstream God of War APK. Install the separately obtained official port per `GOD_OF_WAR.md`. Verify launch, export with a disposable options copy, cancel paths, and manual application on Android. Host CLI: `build/host/rg-gow-profile low ORIGINAL_INI NEW_INI`.

## v0.6 toolchain and playback checks

Run `bash scripts/check-toolchain.sh` to list missing dependencies. After installing command-line tools, JDK 17, Gradle 8.10.2 and rustup, run `bash scripts/setup-android-sdk.sh` to accept SDK licenses interactively and install pinned packages. Then `REQUIRE_RUST=1 bash scripts/test-host.sh` and `bash scripts/build-apk.sh`. The CI workflow also invokes the new Java and Python tests.

The APK verifier now parses ELF64 headers and validates PT_LOAD congruence and bounds, and rejects duplicate ZIP entries. It does not establish that Android can execute the binaries. Keep `apksigner` and `zipalign` checks. Audio telemetry reports application-buffer underruns and frame submission intervals, not display presentation timestamps.

## v0.7 playable candidate

Run `bash scripts/build-playable.sh` after toolchain setup, or pass a clean local checkout of the exact pinned revision as its first argument. It requires network for the first clone unless a local checkout is supplied. It does not download games. The CI path and the actual mGBA build have not been executed in the current environment.

## v0.8 real-core gate
The CI workflow first runs `bash scripts/test-real-mgba.sh`. This builds the exact pinned mGBA revision on Linux, cross-compiles the original test ROM with Clang/LLD/llvm-objcopy, and tests 720 emulated frames, 240x160 framebuffer colors, A-button transitions, audio callback delivery, and reopen. This is mandatory in CI; it is not a substitute for device testing. No copyrighted BIOS or logo is used; this minimal cartridge is designed for mGBA's HLE/skip-BIOS path, not physical hardware. Real-core results are pending until that workflow executes. To reproduce offline on a build machine with a previously obtained clean mGBA checkout, use `bash scripts/test-real-mgba.sh /path/to/mgba`.

After successful APK build, on your ARM64 phone with ADB connected, run `bash scripts/build-homebrew.sh` and `adb push build/homebrew/color_probe.gba /sdcard/Download/color_probe.gba`. Open ReGenesis, tap Import GBA and select the fixture. Expected: green when A is released, red when held, green when released again. Test Stop, reopen, airplane mode and pause/resume; capture logs and memory. The ROM does not generate a tone; audio callback testing checks delivery of PCM, not audible output. Test with user-owned game content separately. Android and engine-specific benchmarks are still required.
